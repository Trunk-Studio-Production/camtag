import SwiftUI

// App per iPhone e iPad: apre il configuratore web pubblicato e gli dà il Bluetooth
// che Safari non ha (BleBridge + bluetooth-polyfill.js). Le card, il simulatore e il
// protocollo restano quelli della pagina; l'app ne tiene una copia per usarla offline,
// aggiornata dal sito quando c'è la rete (SiteStore).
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

// Da dove viene il configuratore web. Di norma la copia dell'app (SiteStore), presa
// dal sito pubblicato. Argomenti di avvio per le prove (dal simulatore il Mac è localhost):
//   -CamTagURL http://localhost:8766/companion/   apre quell'indirizzo dalla rete, senza
//     copia: per lavorare sulla pagina e vedere subito le modifiche.
//   -CamTagSource http://localhost:8767/          prende la copia da lì invece che dal
//     sito: un sito fatto con scripts/build-site.sh, per provare gli aggiornamenti.
enum Site {
    static let published = URL(string: "https://trunk-studio-production.github.io/camtag/")!
    static var direct: URL? { UserDefaults.standard.string(forKey: "CamTagURL").flatMap(URL.init(string:)) }
    static var source: URL { UserDefaults.standard.string(forKey: "CamTagSource").flatMap(URL.init(string:)) ?? published }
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
