import CoreBluetooth
import UIKit
import WebKit

// Il lato nativo di bluetooth-polyfill.js: ogni richiesta della pagina arriva qui
// (`op`), la risposta chiude la sua promessa. Tutto sul thread principale: i
// delegate di CoreBluetooth e WebKit girano lì.
//
// Scritture senza risposta: CoreBluetooth ne tiene poche in coda; quando è piena si
// aspetta peripheralIsReady, e la promessa della pagina si chiude solo dopo l'invio.
// Così la finestra di byte in volo del configuratore web (BLE.window) resta vera.
final class BleBridge: NSObject, ObservableObject, WKScriptMessageHandlerWithReply {
    typealias Reply = (Any?, String?) -> Void

    struct Found: Identifiable {
        let id: UUID
        var name: String
        var rssi: Int
    }

    // Scelta del dispositivo (DevicePicker).
    @Published var picking = false
    @Published var found: [Found] = []
    @Published var radio: CBManagerState = .unknown

    weak var webView: WKWebView?

    private var central: CBCentralManager?
    private var stateWaiters: [() -> Void] = []
    private var peripherals: [UUID: CBPeripheral] = [:]
    private var pickReply: Reply?
    private var pickServices: [CBUUID] = []
    private var pickPrefixes: [String] = []

    private var connectReply: [UUID: Reply] = [:]
    private var connectTimer: [UUID: Timer] = [:]
    private var serviceReply: [UUID: [(CBUUID, Reply)]] = [:]
    private var charReply: [String: [Reply]] = [:]        // chiave: periferica|servizio|caratteristica
    private var writeReply: [String: [Reply]] = [:]
    private var notifyReply: [String: [Reply]] = [:]
    private var pendingWrites: [UUID: [(CBCharacteristic, Data, Reply)]] = [:]

    // MARK: richieste dalla pagina

    func userContentController(_ ucc: WKUserContentController, didReceive message: WKScriptMessage, replyHandler: @escaping Reply) {
        guard let m = message.body as? [String: Any], let op = m["op"] as? String else { return replyHandler(nil, "bad request") }
        if let l = m["lang"] as? String, l == "it" || l == "en" { Lang.current = l }
        let dev = (m["device"] as? String).flatMap(UUID.init(uuidString:))
        let svc = (m["service"] as? String).map(CBUUID.init(string:))
        let chr = (m["char"] as? String).map(CBUUID.init(string:))

        switch op {
        case "availability":
            withRadio { replyHandler(self.central?.state == .poweredOn, nil) }
        case "requestDevice":
            let services = (m["services"] as? [String] ?? []).map(CBUUID.init(string:))
            let prefixes = m["prefixes"] as? [String] ?? []
            requestDevice(services: services, prefixes: prefixes, reply: replyHandler)
        case "connect":
            guard let p = dev.flatMap({ peripherals[$0] }) else { return replyHandler(nil, notFound) }
            connect(p, reply: replyHandler)
        case "disconnect":
            if let p = dev.flatMap({ peripherals[$0] }) { central?.cancelPeripheralConnection(p) }
            replyHandler(nil, nil)
        case "service":
            guard let p = connected(dev), let s = svc else { return replyHandler(nil, lost) }
            if p.services?.contains(where: { $0.uuid == s }) == true { return replyHandler(nil, nil) }
            serviceReply[p.identifier, default: []].append((s, replyHandler))
            p.discoverServices([s])
        case "characteristic":
            guard let p = connected(dev), let s = svc, let c = chr else { return replyHandler(nil, lost) }
            guard let service = p.services?.first(where: { $0.uuid == s }) else { return replyHandler(nil, notFound) }
            if let ch = service.characteristics?.first(where: { $0.uuid == c }) { return replyHandler(props(ch), nil) }
            charReply[key(p, s, c), default: []].append(replyHandler)
            p.discoverCharacteristics([c], for: service)
        case "write":
            guard let p = connected(dev), let ch = characteristic(p, svc, chr) else { return replyHandler(nil, lost) }
            guard let b64 = m["data"] as? String, let data = Data(base64Encoded: b64) else { return replyHandler(nil, "bad data") }
            if m["response"] as? Bool == true {
                writeReply[key(ch), default: []].append(replyHandler)
                p.writeValue(data, for: ch, type: .withResponse)
            } else {
                if data.count > p.maximumWriteValueLength(for: .withoutResponse) {
                    return replyHandler(nil, "write too long (\(data.count) > \(p.maximumWriteValueLength(for: .withoutResponse)))")
                }
                pendingWrites[p.identifier, default: []].append((ch, data, replyHandler))
                pump(p)
            }
        case "notify":
            guard let p = connected(dev), let ch = characteristic(p, svc, chr) else { return replyHandler(nil, lost) }
            let on = m["on"] as? Bool ?? true
            if ch.isNotifying == on { return replyHandler(nil, nil) }
            notifyReply[key(ch), default: []].append(replyHandler)
            p.setNotifyValue(on, for: ch)
        default:
            replyHandler(nil, "unknown op \(op)")
        }
    }

    // MARK: scelta del dispositivo

    private func requestDevice(services: [CBUUID], prefixes: [String], reply: @escaping Reply) {
        if let old = pickReply { old(nil, cancelled) }
        withRadio {
            // La pagina, se requestDevice fallisce, dice solo "Nessun dispositivo scelto":
            // il motivo vero lo dice l'app, poi risponde.
            let problem: String?
            switch self.central?.state {
            case .poweredOn: problem = nil
            case .unauthorized:
                problem = Lang.tr("L'app non ha il permesso di usare il Bluetooth: aprilo in Impostazioni > CamTag.",
                                  "The app is not allowed to use Bluetooth: turn it on in Settings > CamTag.")
            case .poweredOff:
                problem = Lang.tr("Il Bluetooth del telefono è spento: accendilo e riprova.",
                                  "Bluetooth is off on this phone: turn it on and try again.")
            default:
                problem = Lang.tr("Questo dispositivo non ha il Bluetooth.", "This device has no Bluetooth.")
            }
            if let problem {
                return self.alert(problem, settings: self.central?.state == .unauthorized) { reply(nil, problem) }
            }
            self.pickReply = reply
            self.pickServices = services
            self.pickPrefixes = prefixes
            self.found = []
            // Si cercano tutti e si filtrano qui: l'X3 può annunciare il servizio, il nome o tutti e due.
            self.central?.scanForPeripherals(withServices: nil, options: [CBCentralManagerScanOptionAllowDuplicatesKey: true])
            self.picking = true
        }
    }

    func choose(_ id: UUID) {
        guard let p = peripherals[id], let r = pickReply else { return }
        pickReply = nil
        central?.stopScan()
        r(["id": id.uuidString, "name": p.name ?? found.first(where: { $0.id == id })?.name ?? "CamTag"], nil)
        picking = false
    }

    func pickerDismissed() {
        central?.stopScan()
        if let r = pickReply { pickReply = nil; r(nil, cancelled) }
    }

    // MARK: collegamento

    private func connect(_ p: CBPeripheral, reply: @escaping Reply) {
        if p.state == .connected { return reply(nil, nil) }
        connectReply[p.identifier]?(nil, cancelled)
        connectReply[p.identifier] = reply
        p.delegate = self
        central?.connect(p)
        connectTimer[p.identifier]?.invalidate()
        connectTimer[p.identifier] = Timer.scheduledTimer(withTimeInterval: 20, repeats: false) { [weak self] _ in
            guard let self, let r = self.connectReply.removeValue(forKey: p.identifier) else { return }
            self.central?.cancelPeripheralConnection(p)
            r(nil, Lang.tr("Il dispositivo non risponde. Riprova.", "The device is not responding. Try again."))
        }
    }

    private func pump(_ p: CBPeripheral) {
        while var q = pendingWrites[p.identifier], !q.isEmpty, p.canSendWriteWithoutResponse {
            let (ch, data, reply) = q.removeFirst()
            pendingWrites[p.identifier] = q
            p.writeValue(data, for: ch, type: .withoutResponse)
            reply(nil, nil)
        }
    }

    // Tutte le promesse aperte di una periferica che non c'è più.
    private func failAll(_ p: CBPeripheral, _ msg: String) {
        let id = p.identifier.uuidString
        connectTimer.removeValue(forKey: p.identifier)?.invalidate()
        connectReply.removeValue(forKey: p.identifier)?(nil, msg)
        serviceReply.removeValue(forKey: p.identifier)?.forEach { $0.1(nil, msg) }
        for d in [\BleBridge.charReply, \BleBridge.writeReply, \BleBridge.notifyReply] as [ReferenceWritableKeyPath<BleBridge, [String: [Reply]]>] {
            for k in self[keyPath: d].keys where k.hasPrefix(id) { self[keyPath: d].removeValue(forKey: k)?.forEach { $0(nil, msg) } }
        }
        pendingWrites.removeValue(forKey: p.identifier)?.forEach { $0.2(nil, msg) }
    }

    // MARK: aiuti

    private var notFound: String { Lang.tr("Dispositivo non trovato. Riprova.", "Device not found. Try again.") }
    private var lost: String { Lang.tr("Collegamento interrotto. Avvicina il telefono all'X3 e riprova.", "Connection lost. Move the phone closer to the X3 and try again.") }
    private var cancelled: String { Lang.tr("Nessun dispositivo scelto.", "No device chosen.") }

    private func connected(_ id: UUID?) -> CBPeripheral? {
        guard let id, let p = peripherals[id], p.state == .connected else { return nil }
        return p
    }
    private func characteristic(_ p: CBPeripheral, _ s: CBUUID?, _ c: CBUUID?) -> CBCharacteristic? {
        p.services?.first(where: { $0.uuid == s })?.characteristics?.first(where: { $0.uuid == c })
    }
    private func key(_ p: CBPeripheral, _ s: CBUUID, _ c: CBUUID) -> String { "\(p.identifier.uuidString)|\(s.uuidString)|\(c.uuidString)" }
    private func key(_ ch: CBCharacteristic) -> String {
        key(ch.service!.peripheral!, ch.service!.uuid, ch.uuid)
    }
    private func props(_ ch: CBCharacteristic) -> [String: Bool] {
        let p = ch.properties
        return ["read": p.contains(.read), "write": p.contains(.write), "writeWithoutResponse": p.contains(.writeWithoutResponse),
                "notify": p.contains(.notify), "indicate": p.contains(.indicate)]
    }
    // Nomi dei UUID come li scrive la pagina (minuscoli), per __camtagBle.value.
    private func web(_ u: CBUUID) -> String { u.uuidString.lowercased() }

    // Il primo uso crea il central (e fa comparire la richiesta del permesso); si
    // aspetta che dica il suo stato prima di rispondere.
    private func withRadio(_ then: @escaping () -> Void) {
        if central == nil { central = CBCentralManager(delegate: self, queue: nil) }
        if central!.state == .unknown || central!.state == .resetting { stateWaiters.append(then) } else { then() }
    }

    private func alert(_ msg: String, settings: Bool, then: @escaping () -> Void) {
        var top = webView?.window?.rootViewController
        while let next = top?.presentedViewController { top = next }
        guard let top else { return then() }
        let a = UIAlertController(title: "Bluetooth", message: msg, preferredStyle: .alert)
        if settings, let url = URL(string: UIApplication.openSettingsURLString) {
            a.addAction(UIAlertAction(title: Lang.tr("Impostazioni", "Settings"), style: .default) { _ in UIApplication.shared.open(url); then() })
        }
        a.addAction(UIAlertAction(title: "OK", style: settings ? .cancel : .default) { _ in then() })
        top.present(a, animated: true)
    }

    private func js(_ code: String) { webView?.evaluateJavaScript(code, completionHandler: nil) }
}

extension BleBridge: CBCentralManagerDelegate {
    func centralManagerDidUpdateState(_ c: CBCentralManager) {
        radio = c.state
        if c.state != .unknown && c.state != .resetting {
            let w = stateWaiters; stateWaiters = []
            w.forEach { $0() }
        }
        if c.state != .poweredOn {
            for p in peripherals.values { failAll(p, lost); js("__camtagBle.disconnected('\(p.identifier.uuidString)')") }
        }
    }

    func centralManager(_ c: CBCentralManager, didDiscover p: CBPeripheral, advertisementData ad: [String: Any], rssi: NSNumber) {
        guard pickReply != nil else { return }
        let name = (ad[CBAdvertisementDataLocalNameKey] as? String) ?? p.name ?? ""
        let uuids = (ad[CBAdvertisementDataServiceUUIDsKey] as? [CBUUID] ?? []) + (ad[CBAdvertisementDataOverflowServiceUUIDsKey] as? [CBUUID] ?? [])
        let match = uuids.contains(where: pickServices.contains) || pickPrefixes.contains(where: { !$0.isEmpty && name.hasPrefix($0) })
        guard match else { return }
        peripherals[p.identifier] = p
        let r = rssi.intValue == 127 ? -100 : rssi.intValue
        if let i = found.firstIndex(where: { $0.id == p.identifier }) {
            if !name.isEmpty { found[i].name = name }
            found[i].rssi = r
        } else {
            found.append(Found(id: p.identifier, name: name.isEmpty ? "CamTag" : name, rssi: r))
        }
    }

    func centralManager(_ c: CBCentralManager, didConnect p: CBPeripheral) {
        connectTimer.removeValue(forKey: p.identifier)?.invalidate()
        connectReply.removeValue(forKey: p.identifier)?(nil, nil)
    }

    func centralManager(_ c: CBCentralManager, didFailToConnect p: CBPeripheral, error: Error?) {
        failAll(p, error?.localizedDescription ?? lost)
    }

    func centralManager(_ c: CBCentralManager, didDisconnectPeripheral p: CBPeripheral, error: Error?) {
        failAll(p, lost)
        js("__camtagBle.disconnected('\(p.identifier.uuidString)')")
    }
}

extension BleBridge: CBPeripheralDelegate {
    func peripheral(_ p: CBPeripheral, didDiscoverServices error: Error?) {
        let waiting = serviceReply.removeValue(forKey: p.identifier) ?? []
        for (s, r) in waiting {
            if let error { r(nil, error.localizedDescription) }
            else if p.services?.contains(where: { $0.uuid == s }) == true { r(nil, nil) }
            else { r(nil, Lang.tr("Il dispositivo non è un CamTag.", "The device is not a CamTag.")) }
        }
    }

    func peripheral(_ p: CBPeripheral, didDiscoverCharacteristicsFor s: CBService, error: Error?) {
        for k in charReply.keys where k.hasPrefix("\(p.identifier.uuidString)|\(s.uuid.uuidString)|") {
            let c = CBUUID(string: String(k.split(separator: "|")[2]))
            let replies = charReply.removeValue(forKey: k) ?? []
            if let ch = s.characteristics?.first(where: { $0.uuid == c }) { replies.forEach { $0(props(ch), nil) } }
            else { replies.forEach { $0(nil, error?.localizedDescription ?? notFound) } }
        }
    }

    func peripheral(_ p: CBPeripheral, didWriteValueFor ch: CBCharacteristic, error: Error?) {
        let k = key(ch)
        guard var q = writeReply[k], !q.isEmpty else { return }
        let r = q.removeFirst()
        writeReply[k] = q
        r(nil, error?.localizedDescription)
    }

    func peripheralIsReady(toSendWriteWithoutResponse p: CBPeripheral) { pump(p) }

    func peripheral(_ p: CBPeripheral, didUpdateNotificationStateFor ch: CBCharacteristic, error: Error?) {
        notifyReply.removeValue(forKey: key(ch))?.forEach { $0(nil, error?.localizedDescription) }
    }

    func peripheral(_ p: CBPeripheral, didUpdateValueFor ch: CBCharacteristic, error: Error?) {
        guard error == nil, let v = ch.value, let s = ch.service else { return }
        js("__camtagBle.value('\(p.identifier.uuidString)','\(web(s.uuid))','\(web(ch.uuid))','\(v.base64EncodedString())')")
    }
}
