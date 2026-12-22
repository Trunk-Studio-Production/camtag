import SafariServices
import SwiftUI
import WebKit

// Il configuratore web a tutto schermo. Oltre al Bluetooth, l'app fa quello che
// farebbe il browser: i file scaricati (zip, .bmp, progetto) vanno nel foglio di
// condivisione, i link esterni si aprono in Safari, il manuale resta qui (si torna
// indietro scorrendo dal bordo sinistro). La pagina viene dalla copia dell'app
// (camtag://app/, SiteStore), che si aggiorna dal sito quando c'è la rete.
struct WebView: UIViewRepresentable {
    let ble: BleBridge

    func makeCoordinator() -> Coordinator { Coordinator(ble: ble) }

    func makeUIView(context: Context) -> WKWebView {
        let cfg = WKWebViewConfiguration()
        let ucc = cfg.userContentController
        if let u = Bundle.main.url(forResource: "bluetooth-polyfill", withExtension: "js"), let src = try? String(contentsOf: u) {
            ucc.addUserScript(WKUserScript(source: src, injectionTime: .atDocumentStart, forMainFrameOnly: true, in: .page))
        }
        // "Prima installazione" usa Web Serial (Chrome o Edge da computer): dal telefono
        // non si può, quindi nell'app il blocco non c'è. La pagina resta com'è.
        let css = "#bleDlg .usb:has(a[href=\"install/\"]) { display: none !important; }"
        ucc.addUserScript(WKUserScript(source: "document.head.append(Object.assign(document.createElement('style'), { textContent: '\(css)' }));",
                                       injectionTime: .atDocumentEnd, forMainFrameOnly: true, in: .page))
        ucc.addScriptMessageHandler(ble, contentWorld: .page, name: "camtagBle")
        ucc.add(context.coordinator, contentWorld: .page, name: "camtagMigrate")
        cfg.setURLSchemeHandler(SiteSchemeHandler(), forURLScheme: SiteStore.scheme)
        cfg.websiteDataStore = .default()   // localStorage: il lavoro resta tra un'apertura e l'altra
        cfg.allowsInlineMediaPlayback = true

        let wv = WKWebView(frame: .zero, configuration: cfg)
        let bg = UIColor(red: 0x12 / 255, green: 0x12 / 255, blue: 0x12 / 255, alpha: 1)
        wv.isOpaque = false
        wv.backgroundColor = bg
        wv.scrollView.backgroundColor = bg
        wv.underPageBackgroundColor = bg
        wv.allowsBackForwardNavigationGestures = true
        wv.allowsLinkPreview = false
        wv.navigationDelegate = context.coordinator
        wv.uiDelegate = context.coordinator
        #if DEBUG
        if #available(iOS 16.4, *) { wv.isInspectable = true }   // Safari > Sviluppo
        #endif
        ble.webView = wv
        context.coordinator.webView = wv
        context.coordinator.start()
        return wv
    }

    func updateUIView(_ uiView: WKWebView, context: Context) {}

    final class Coordinator: NSObject, WKNavigationDelegate, WKUIDelegate, WKDownloadDelegate, WKScriptMessageHandler {
        let ble: BleBridge
        weak var webView: WKWebView?
        private var files: [ObjectIdentifier: URL] = [:]
        private let store = SiteStore.shared
        private var migrating = false
        private var saveMigrated = false   // dati del vecchio indirizzo in viaggio verso la copia
        private var checkAfterLoad = false
        private var pageReady = false   // la copia è aperta: un aggiornamento non la cambia più sotto la pagina
        private let migratedKey = "CamTagMigrated"

        init(ble: BleBridge) {
            self.ble = ble
            super.init()
            // Tornando all'app si riguarda se c'è una versione nuova (non più di una volta ogni 10 minuti).
            NotificationCenter.default.addObserver(forName: UIApplication.didBecomeActiveNotification, object: nil, queue: .main) { [weak self] _ in
                guard let self, self.pageReady, Date().timeIntervalSince(self.store.lastCheck) > 600 else { return }
                self.checkForUpdate()
            }
        }

        // MARK: apertura e copia offline

        func start() {
            guard let wv = webView else { return }
            if let u = Site.direct { wv.load(URLRequest(url: u)); return }
            if UserDefaults.standard.bool(forKey: migratedKey) { open() } else { migrate() }
        }

        // Fino alla 0.1.0 (build 2) l'app apriva il sito pubblicato e il lavoro stava nel
        // localStorage di quell'indirizzo. Una volta sola lo si legge, senza rete, con una
        // pagina simulata allo stesso indirizzo, e la copia offline lo riscrive nel suo.
        // È fatta (migratedKey) solo quando il configuratore web si apre con quei dati: se
        // prima manca la rete per la copia, o l'app si chiude, alla prossima apertura si rifà.
        private func migrate() {
            migrating = true
            let js = "const d={};for(let i=0;i<localStorage.length;i++){const k=localStorage.key(i);d[k]=localStorage.getItem(k)}webkit.messageHandlers.camtagMigrate.postMessage(d)"
            webView?.loadSimulatedRequest(URLRequest(url: Site.published), responseHTML: "<!doctype html><script>\(js)</script>")
            DispatchQueue.main.asyncAfter(deadline: .now() + 3) { [weak self] in   // se la pagina non risponde
                guard let self, self.migrating else { return }
                self.migrating = false
                self.open()
            }
        }

        func userContentController(_ ucc: WKUserContentController, didReceive message: WKScriptMessage) {
            guard migrating, message.name == "camtagMigrate" else { return }
            migrated((message.body as? [String: Any] ?? [:]).compactMapValues { $0 as? String })
        }

        private func migrated(_ data: [String: String]) {
            migrating = false
            if data.isEmpty { UserDefaults.standard.set(true, forKey: migratedKey) } else { store.migration = data; saveMigrated = true }
            open()
        }

        private func open() {
            guard let wv = webView else { return }
            if store.hasCopy {
                let u = store.migration != nil ? SiteStore.home.appendingPathComponent("__migrate.html") : SiteStore.home
                checkAfterLoad = true   // dopo l'apertura: la pagina parte subito dalla sua copia
                wv.load(URLRequest(url: u))
                return
            }
            // Prima apertura: la copia si scarica adesso, poi si apre.
            showMessage(Lang.tr("Scarico il configuratore web…", "Downloading the web configurator…"), nil, retry: false)
            Task { @MainActor in
                if await store.update() { open() } else {
                    showMessage(Lang.tr("Il configuratore web non si apre", "The web configurator does not open"),
                                Lang.tr("La prima volta serve la connessione a internet, per scaricarlo. Poi funziona anche offline. Controlla la rete e riprova.",
                                        "The first time it needs an internet connection, to download it. After that it also works offline. Check the network and try again."),
                                retry: true)
                }
            }
        }

        // Con la rete: se il sito ha una versione nuova la si scarica, e la pagina propone
        // di ricaricare (checkBuild legge build.txt, che dice la più nuova).
        private func checkForUpdate() {
            Task { @MainActor in
                guard await store.update() else { return }
                _ = try? await webView?.evaluateJavaScript("typeof checkBuild === 'function' && checkBuild(), 0")
            }
        }

        // MARK: navigazione

        func webView(_ wv: WKWebView, decidePolicyFor action: WKNavigationAction, preferences: WKWebpagePreferences,
                     decisionHandler: @escaping (WKNavigationActionPolicy, WKWebpagePreferences) -> Void) {
            if action.shouldPerformDownload { return decisionHandler(.download, preferences) }
            guard let url = action.request.url, action.targetFrame?.isMainFrame != false else { return decisionHandler(.allow, preferences) }
            switch url.scheme?.lowercased() {
            case SiteStore.scheme:
                if store.hasCopy { return decisionHandler(.allow, preferences) }
                decisionHandler(.cancel, preferences)   // "Riprova" senza copia: si riscarica
                open()
            case "http", "https":
                if isOurs(url) || migrating && url == Site.published { return decisionHandler(.allow, preferences) }
                decisionHandler(.cancel, preferences)
                if url.host?.hasSuffix("apple.com") == true { UIApplication.shared.open(url) } else { openInSafari(url) }
            case "blob", "data", "about":
                decisionHandler(.allow, preferences)
            default:
                decisionHandler(.cancel, preferences)
                UIApplication.shared.open(url)
            }
        }

        func webView(_ wv: WKWebView, decidePolicyFor response: WKNavigationResponse, decisionHandler: @escaping (WKNavigationResponsePolicy) -> Void) {
            decisionHandler(response.canShowMIMEType ? .allow : .download)
        }

        func webView(_ wv: WKWebView, navigationAction: WKNavigationAction, didBecome download: WKDownload) { download.delegate = self }
        func webView(_ wv: WKWebView, navigationResponse: WKNavigationResponse, didBecome download: WKDownload) { download.delegate = self }

        // window.open e target="_blank": la pagina, se non ha una finestra, apre il
        // link nella stessa scheda (companion/index.html), e lì decide decidePolicyFor.
        func webView(_ wv: WKWebView, createWebViewWith cfg: WKWebViewConfiguration, for action: WKNavigationAction,
                     windowFeatures: WKWindowFeatures) -> WKWebView? { nil }

        // Con -CamTagURL, senza rete (o con il server spento) la prima apertura fallisce.
        func webView(_ wv: WKWebView, didFailProvisionalNavigation nav: WKNavigation!, withError error: Error) {
            let e = error as NSError
            if e.code == NSURLErrorCancelled || e.domain == "WebKitErrorDomain" || Site.direct == nil { return }
            if wv.url == nil || wv.backForwardList.currentItem == nil {
                showMessage(Lang.tr("Il configuratore web non si apre", "The web configurator does not open"), e.localizedDescription, retry: true)
            }
        }

        func webView(_ wv: WKWebView, didFinish nav: WKNavigation!) {
            guard checkAfterLoad, wv.url?.scheme == SiteStore.scheme, wv.url?.lastPathComponent != "__migrate.html" else { return }
            if saveMigrated, store.migration == nil {   // __migrate.html li ha scritti e ha aperto la pagina
                saveMigrated = false
                UserDefaults.standard.set(true, forKey: migratedKey)
            }
            checkAfterLoad = false
            pageReady = true
            checkForUpdate()
        }

        func webViewWebContentProcessDidTerminate(_ wv: WKWebView) { wv.reload() }

        private func isOurs(_ url: URL) -> Bool {
            guard let site = Site.direct else { return false }
            return url.host == site.host && url.port == site.port
        }

        private func showMessage(_ title: String, _ body: String?, retry: Bool) {
            let esc = { (t: String) in t.replacingOccurrences(of: "&", with: "&amp;").replacingOccurrences(of: "<", with: "&lt;") }
            let again = (Site.direct ?? SiteStore.home).absoluteString
            let html = """
            <!doctype html><meta name="viewport" content="width=device-width,initial-scale=1">
            <style>body{background:#121212;color:#ecebe6;font:17px -apple-system,system-ui;display:flex;min-height:90vh;
            align-items:center;justify-content:center;text-align:center;padding:24px}p{color:#9a9993}
            a{display:inline-block;margin-top:12px;padding:10px 20px;border-radius:8px;background:#bbff00;color:#161a00;text-decoration:none;font-weight:600}</style>
            <div><h2>\(esc(title))</h2>\(body.map { "<p>\(esc($0))</p>" } ?? "")\(retry ? "<a href=\"\(again)\">\(Lang.tr("Riprova", "Try again"))</a>" : "")</div>
            """
            webView?.loadHTMLString(html, baseURL: nil)
        }

        private func openInSafari(_ url: URL) {
            guard let top = topController() else { return UIApplication.shared.open(url) }
            let vc = SFSafariViewController(url: url)
            vc.preferredControlTintColor = UIColor(red: 0xbb / 255, green: 1, blue: 0, alpha: 1)
            top.present(vc, animated: true)
        }

        private func topController() -> UIViewController? {
            var vc = webView?.window?.rootViewController
            while let next = vc?.presentedViewController { vc = next }
            return vc
        }

        // MARK: file scaricati → foglio di condivisione (Salva in File, AirDrop…)

        func download(_ d: WKDownload, decideDestinationUsing response: URLResponse, suggestedFilename: String,
                      completionHandler: @escaping (URL?) -> Void) {
            let dir = FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString, isDirectory: true)
            try? FileManager.default.createDirectory(at: dir, withIntermediateDirectories: true)
            let url = dir.appendingPathComponent(suggestedFilename.isEmpty ? "camtag" : suggestedFilename)
            files[ObjectIdentifier(d)] = url
            completionHandler(url)
        }

        func downloadDidFinish(_ d: WKDownload) {
            guard let url = files.removeValue(forKey: ObjectIdentifier(d)), let top = topController() else { return }
            let vc = UIActivityViewController(activityItems: [url], applicationActivities: nil)
            if let pop = vc.popoverPresentationController, let v = webView {   // iPad
                pop.sourceView = v
                pop.sourceRect = CGRect(x: v.bounds.midX, y: v.bounds.midY, width: 1, height: 1)
                pop.permittedArrowDirections = []
            }
            top.present(vc, animated: true)
        }

        func download(_ d: WKDownload, didFailWithError error: Error, resumeData: Data?) {
            files.removeValue(forKey: ObjectIdentifier(d))
        }
    }
}
