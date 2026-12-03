import SafariServices
import SwiftUI
import WebKit

// Il configuratore web a tutto schermo. Oltre al Bluetooth, l'app fa quello che
// farebbe il browser: i file scaricati (zip, .bmp, progetto) vanno nel foglio di
// condivisione, i link esterni si aprono in Safari, il manuale resta qui (si torna
// indietro scorrendo dal bordo sinistro).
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
        wv.load(URLRequest(url: Site.url))
        return wv
    }

    func updateUIView(_ uiView: WKWebView, context: Context) {}

    final class Coordinator: NSObject, WKNavigationDelegate, WKUIDelegate, WKDownloadDelegate {
        let ble: BleBridge
        weak var webView: WKWebView?
        private var files: [ObjectIdentifier: URL] = [:]

        init(ble: BleBridge) { self.ble = ble }

        // MARK: navigazione

        func webView(_ wv: WKWebView, decidePolicyFor action: WKNavigationAction, preferences: WKWebpagePreferences,
                     decisionHandler: @escaping (WKNavigationActionPolicy, WKWebpagePreferences) -> Void) {
            if action.shouldPerformDownload { return decisionHandler(.download, preferences) }
            guard let url = action.request.url, action.targetFrame?.isMainFrame != false else { return decisionHandler(.allow, preferences) }
            switch url.scheme?.lowercased() {
            case "http", "https":
                if isOurs(url) { return decisionHandler(.allow, preferences) }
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

        // Senza rete (o con il sito irraggiungibile) la prima apertura fallisce.
        func webView(_ wv: WKWebView, didFailProvisionalNavigation nav: WKNavigation!, withError error: Error) {
            let e = error as NSError
            if e.code == NSURLErrorCancelled || e.domain == "WebKitErrorDomain" { return }
            if wv.url == nil || wv.backForwardList.currentItem == nil { showOffline(wv, error: e) }
        }

        func webViewWebContentProcessDidTerminate(_ wv: WKWebView) { wv.reload() }

        private func isOurs(_ url: URL) -> Bool {
            let site = Site.url
            return url.host == site.host && url.port == site.port
        }

        private func showOffline(_ wv: WKWebView, error: NSError) {
            let title = Lang.tr("Il configuratore web non si apre", "The web configurator does not open")
            let body = Lang.tr("Serve la connessione a internet la prima volta e a ogni aggiornamento. Controlla la rete e riprova.",
                               "It needs an internet connection the first time and for every update. Check the network and try again.")
            let retry = Lang.tr("Riprova", "Try again")
            let html = """
            <!doctype html><meta name="viewport" content="width=device-width,initial-scale=1">
            <style>body{background:#121212;color:#ecebe6;font:17px -apple-system,system-ui;display:flex;min-height:90vh;
            align-items:center;justify-content:center;text-align:center;padding:24px}p{color:#9a9993}
            a{display:inline-block;margin-top:12px;padding:10px 20px;border-radius:8px;background:#bbff00;color:#161a00;text-decoration:none;font-weight:600}</style>
            <div><h2>\(title)</h2><p>\(body)</p><p><small>\(error.localizedDescription)</small></p><a href="\(Site.url.absoluteString)">\(retry)</a></div>
            """
            wv.loadHTMLString(html, baseURL: nil)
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
