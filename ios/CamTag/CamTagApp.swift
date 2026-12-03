import SwiftUI

// App per iPhone e iPad: apre il configuratore web pubblicato e gli dà il Bluetooth
// che Safari non ha (BleBridge + bluetooth-polyfill.js). Le card, il simulatore e il
// protocollo restano quelli della pagina: l'app non ne ha una copia sua.
@main
struct CamTagApp: App {
    var body: some Scene {
        WindowGroup {
            ContentView()
                .preferredColorScheme(.dark)
        }
    }
}

// Lingua dei pochi testi nativi: quella dell'interfaccia del configuratore web, che
// la pagina passa con le richieste; prima, quella del sistema.
enum Lang {
    static var current: String = Locale.preferredLanguages.first?.hasPrefix("it") == true ? "it" : "en"
    static func tr(_ it: String, _ en: String) -> String { current == "it" ? it : en }
}

// Indirizzo del configuratore web. Per provarne una copia locale (dal simulatore il
// Mac è localhost): argomento di avvio `-CamTagURL http://localhost:8766/companion/`.
enum Site {
    static let published = URL(string: "https://trunk-studio-production.github.io/camtag/")!
    static var url: URL {
        if let s = UserDefaults.standard.string(forKey: "CamTagURL"), let u = URL(string: s) { return u }
        return published
    }
}

struct ContentView: View {
    @StateObject private var ble = BleBridge()

    var body: some View {
        WebView(ble: ble)
            .ignoresSafeArea(.container, edges: .bottom)
            .background(Color(red: 0x12 / 255, green: 0x12 / 255, blue: 0x12 / 255).ignoresSafeArea())
            .sheet(isPresented: $ble.picking, onDismiss: { ble.pickerDismissed() }) {
                DevicePicker(ble: ble)
            }
    }
}
