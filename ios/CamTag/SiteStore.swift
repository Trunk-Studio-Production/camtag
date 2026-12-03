import CryptoKit
import Foundation
import WebKit

// Copia offline del configuratore web. L'app apre sempre la sua copia (camtag://app/),
// anche senza rete: sul set può non esserci. Con la rete controlla il sito pubblicato
// (manifest.json, scritto da scripts/build-site.sh) e, se la versione è un'altra,
// scarica solo i file cambiati, li verifica con l'impronta SHA-256 e la tiene accanto
// alla vecchia. La pagina la vede da build.txt, che dice sempre la versione più nuova,
// e chiede lei di ricaricare (riquadro "nuova versione", `checkBuild`): così niente
// cambia sotto un trasferimento Bluetooth. Le copie stanno in Application Support,
// che iOS non svuota da sé; restano finché non ne arriva una più nuova.
final class SiteStore {
    static let shared = SiteStore()
    static let scheme = "camtag"
    static let home = URL(string: "camtag://app/")!

    private let fm = FileManager.default
    private let root: URL
    private let newestKey = "CamTagSiteBuild"
    private var updating: Task<Bool, Never>?
    private(set) var lastCheck = Date.distantPast

    // Versione più nuova completa (scaricata e verificata) e quella che la pagina aperta
    // usa: un documento prende i file dalla versione con cui si è aperto.
    private(set) var newest: String?
    private var active: String?

    // Dati da portare dal vecchio indirizzo https (vedi WebView.migrate): li scrive una
    // pagina che il gestore genera una volta sola, prima di aprire il configuratore web.
    var migration: [String: String]?

    private init() {
        root = fm.urls(for: .applicationSupportDirectory, in: .userDomainMask)[0].appendingPathComponent("Site", isDirectory: true)
        try? fm.createDirectory(at: root, withIntermediateDirectories: true)
        if let b = UserDefaults.standard.string(forKey: newestKey), fm.fileExists(atPath: dir(b).appendingPathComponent("manifest.json").path) {
            newest = b
        }
        prune()
    }

    var hasCopy: Bool { newest != nil }

    private func dir(_ build: String) -> URL { root.appendingPathComponent(build, isDirectory: true) }

    private func manifest(_ build: String) -> [String: String] {
        guard let d = try? Data(contentsOf: dir(build).appendingPathComponent("manifest.json")),
              let j = try? JSONSerialization.jsonObject(with: d) as? [String: Any] else { return [:] }
        return j["files"] as? [String: String] ?? [:]
    }

    // Tiene solo la versione più nuova e quella aperta.
    private func prune() {
        let keep = Set([newest, active].compactMap { $0 })
        for u in (try? fm.contentsOfDirectory(at: root, includingPropertiesForKeys: nil)) ?? [] where !keep.contains(u.lastPathComponent) {
            try? fm.removeItem(at: u)
        }
    }

    // MARK: aggiornamento

    // true se è arrivata una versione nuova. Una sola alla volta: chi chiama mentre è in
    // corso aspetta la stessa.
    @MainActor
    func update() async -> Bool {
        if let t = updating { return await t.value }
        let t = Task { await fetchUpdate() }
        updating = t
        let r = await t.value
        updating = nil
        lastCheck = Date()
        return r
    }

    @MainActor
    private func fetchUpdate() async -> Bool {
        let src = Site.source
        let cfg = URLSessionConfiguration.ephemeral
        cfg.timeoutIntervalForRequest = 20
        cfg.requestCachePolicy = .reloadIgnoringLocalCacheData
        let session = URLSession(configuration: cfg)
        defer { session.finishTasksAndInvalidate() }

        func get(_ path: String, _ query: String) async throws -> Data {
            guard let u = URL(string: path + query, relativeTo: src) else { throw URLError(.badURL) }
            let (d, r) = try await session.data(for: URLRequest(url: u))
            guard (r as? HTTPURLResponse)?.statusCode == 200 else { throw URLError(.badServerResponse) }
            return d
        }

        do {
            let raw = try await get("manifest.json", "?t=\(Int(Date().timeIntervalSince1970))")
            guard let j = try JSONSerialization.jsonObject(with: raw) as? [String: Any],
                  let build = j["build"] as? String, build.range(of: "^[0-9a-f]{7,40}$", options: .regularExpression) != nil,
                  let files = j["files"] as? [String: String], files["index.html"] != nil else { return false }
            if build == newest { return false }

            let old = newest.map { (manifest($0), dir($0)) }
            let tmp = root.appendingPathComponent(".tmp-\(build)", isDirectory: true)
            try? fm.removeItem(at: tmp)
            try fm.createDirectory(at: tmp, withIntermediateDirectories: true)
            for (path, hash) in files {
                guard !path.hasPrefix("/"), !path.contains("..") else { throw URLError(.badURL) }
                let to = tmp.appendingPathComponent(path)
                try fm.createDirectory(at: to.deletingLastPathComponent(), withIntermediateDirectories: true)
                if case let (m, d)? = old, m[path] == hash, (try? fm.copyItem(at: d.appendingPathComponent(path), to: to)) != nil { continue }
                let data = try await get(path, "?v=\(build)")
                guard SHA256.hash(data: data).map({ String(format: "%02x", $0) }).joined() == hash else { throw URLError(.cannotDecodeContentData) }
                try data.write(to: to)
            }
            try raw.write(to: tmp.appendingPathComponent("manifest.json"))   // per ultimo: la copia è completa
            let final = dir(build)
            try? fm.removeItem(at: final)
            try fm.moveItem(at: tmp, to: final)
            newest = build
            UserDefaults.standard.set(build, forKey: newestKey)
            prune()
            return true
        } catch {
            for u in (try? fm.contentsOfDirectory(at: root, includingPropertiesForKeys: nil)) ?? [] where u.lastPathComponent.hasPrefix(".tmp-") {
                try? fm.removeItem(at: u)
            }
            return false
        }
    }

    // MARK: camtag://app/… per la pagina

    fileprivate func response(for request: URLRequest) -> (Int, String, Data) {
        guard let url = request.url, let newest else { return (404, "text/plain", Data()) }
        // URLComponents tiene la "/" finale (URL.path la toglie): "manual/" è manual/index.html.
        var path = URLComponents(url: url, resolvingAgainstBaseURL: false)?.path ?? url.path
        if path.hasPrefix("/") { path.removeFirst() }
        if path.isEmpty || path.hasSuffix("/") { path += "index.html" }

        if path == "__migrate.html", let data = migration {
            migration = nil
            let json = (try? JSONSerialization.data(withJSONObject: data)).flatMap { String(data: $0, encoding: .utf8) } ?? "{}"
            // JSONSerialization scrive "/" come "\/": "</script>" non chiude lo script.
            let html = "<!doctype html><meta charset=utf-8><script>const d=\(json);for(const k in d)if(localStorage.getItem(k)===null)localStorage.setItem(k,d[k]);location.replace('./')</script>"
            return (200, "text/html; charset=utf-8", Data(html.utf8))
        }
        // Un documento nuovo (apertura, ricarica, manuale) prende la versione più nuova;
        // i suoi file vengono dalla stessa. build.txt dice sempre la più nuova.
        if request.mainDocumentURL == url || active == nil { active = newest; prune() }
        let build = path == "build.txt" ? newest : active ?? newest
        guard !path.contains(".."), let data = try? Data(contentsOf: dir(build).appendingPathComponent(path)) else {
            return (404, "text/plain", Data())
        }
        return (200, Self.mime(path), data)
    }

    private static func mime(_ path: String) -> String {
        switch (path as NSString).pathExtension.lowercased() {
        case "html": return "text/html; charset=utf-8"
        case "js", "mjs": return "text/javascript; charset=utf-8"
        case "json": return "application/json"
        case "css": return "text/css; charset=utf-8"
        case "png": return "image/png"
        case "jpg", "jpeg": return "image/jpeg"
        case "svg": return "image/svg+xml"
        case "gif": return "image/gif"
        case "woff2": return "font/woff2"
        case "txt", "md", "py": return "text/plain; charset=utf-8"
        default: return "application/octet-stream"
        }
    }
}

final class SiteSchemeHandler: NSObject, WKURLSchemeHandler {
    func webView(_ webView: WKWebView, start task: WKURLSchemeTask) {
        let (status, type, data) = SiteStore.shared.response(for: task.request)
        let headers = ["Content-Type": type, "Content-Length": String(data.count), "Cache-Control": "no-cache"]
        let r = HTTPURLResponse(url: task.request.url!, statusCode: status, httpVersion: "HTTP/1.1", headerFields: headers)!
        task.didReceive(r)
        task.didReceive(data)
        task.didFinish()
    }

    func webView(_ webView: WKWebView, stop task: WKURLSchemeTask) {}
}
