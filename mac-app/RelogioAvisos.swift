// Relógio Avisos — app de barra de menus que repassa para o Relógio Construtor os avisos
// do Teams, do WhatsApp (e outros apps escolhidos) que chegam no Mac.
// Lê a central de notificações do macOS só para leitura e manda pela rede local para
// http://<relógio>/api/notify. Nada sai da sua casa.
//
// Compilar: ./build.sh   (precisa só das Ferramentas de Linha de Comando do Xcode)

import AppKit
import SQLite3
import ServiceManagement
import WebKit

// MARK: - Ajustes

struct AppDef { let key: String; let name: String; let ids: [String]; let src: String; let onByDefault: Bool }
let APPS: [AppDef] = [
    AppDef(key: "teams", name: "Microsoft Teams", ids: ["com.microsoft.teams2", "com.microsoft.teams"], src: "teams", onByDefault: true),
    AppDef(key: "whatsapp", name: "WhatsApp", ids: ["net.whatsapp.whatsapp", "desktop.whatsapp", "whatsapp"], src: "whatsapp", onByDefault: true),
    AppDef(key: "outlook", name: "Outlook", ids: ["com.microsoft.outlook"], src: "email", onByDefault: false),
    AppDef(key: "mail", name: "Mail", ids: ["com.apple.mail"], src: "email", onByDefault: false),
    AppDef(key: "slack", name: "Slack", ids: ["com.tinyspeck.slackmacgap"], src: "chat", onByDefault: false),
    AppDef(key: "telegram", name: "Telegram", ids: ["ru.keepcoder.telegram", "com.tdesktop.telegram"], src: "chat", onByDefault: false),
    AppDef(key: "calendar", name: "Calendário", ids: ["com.apple.ical"], src: "agenda", onByDefault: false),
]

final class Prefs {
    static let d = UserDefaults.standard
    static var address: String { get { d.string(forKey: "address") ?? "relogio.local" } set { d.set(newValue, forKey: "address") } }
    static var enabled: Bool { get { d.object(forKey: "enabled") as? Bool ?? true } set { d.set(newValue, forKey: "enabled") } }
    static var showText: Bool { get { d.object(forKey: "showText") as? Bool ?? true } set { d.set(newValue, forKey: "showText") } }
    static func appOn(_ a: AppDef) -> Bool { d.object(forKey: "app." + a.key) as? Bool ?? a.onByDefault }
    static func setApp(_ a: AppDef, _ on: Bool) { d.set(on, forKey: "app." + a.key) }
}

// MARK: - Central de notificações

struct Notice { let app: String; let title: String; let subtitle: String; let body: String }

final class NotificationDB {
    enum State { case ok, noPermission(String), missing }
    private(set) var state: State = .missing
    private var lastId: Int64 = -1
    let path: String

    init() {
        var candidates = [NSHomeDirectory() + "/Library/Group Containers/group.com.apple.usernoted/db2/db"]
        var buf = [CChar](repeating: 0, count: 1024)
        if confstr(_CS_DARWIN_USER_DIR, &buf, buf.count) > 0 {
            candidates.append(String(cString: buf) + "com.apple.notificationcenter/db2/db")
        }
        path = candidates.first(where: { FileManager.default.fileExists(atPath: $0) }) ?? candidates[0]
    }

    private func open() -> OpaquePointer? {
        var db: OpaquePointer?
        let rc = sqlite3_open_v2("file:\(path)?mode=ro", &db, SQLITE_OPEN_READONLY | SQLITE_OPEN_URI, nil)
        if rc != SQLITE_OK {
            state = .noPermission(String(cString: sqlite3_errstr(rc)))
            sqlite3_close(db); return nil
        }
        sqlite3_busy_timeout(db, 1500)
        return db
    }

    /// Lê os avisos novos desde a última chamada. Na primeira vez só marca onde está (não repete os antigos).
    func poll() -> [Notice] {
        guard let db = open() else { return [] }
        defer { sqlite3_close(db) }
        if lastId < 0 {
            var st: OpaquePointer?
            guard sqlite3_prepare_v2(db, "SELECT IFNULL(MAX(rec_id),0) FROM record", -1, &st, nil) == SQLITE_OK else {
                state = .noPermission(String(cString: sqlite3_errmsg(db))); return []
            }
            defer { sqlite3_finalize(st) }
            if sqlite3_step(st) == SQLITE_ROW { lastId = sqlite3_column_int64(st, 0) }
            state = .ok
            return []
        }
        var st: OpaquePointer?
        guard sqlite3_prepare_v2(db, "SELECT rec_id, data FROM record WHERE rec_id > ? ORDER BY rec_id", -1, &st, nil) == SQLITE_OK else {
            state = .noPermission(String(cString: sqlite3_errmsg(db))); return []
        }
        defer { sqlite3_finalize(st) }
        sqlite3_bind_int64(st, 1, lastId)
        var out: [Notice] = []
        while sqlite3_step(st) == SQLITE_ROW {
            lastId = max(lastId, sqlite3_column_int64(st, 0))
            guard let bytes = sqlite3_column_blob(st, 1) else { continue }
            let data = Data(bytes: bytes, count: Int(sqlite3_column_bytes(st, 1)))
            guard let plist = try? PropertyListSerialization.propertyList(from: data, options: [], format: nil) as? [String: Any] else { continue }
            let req = plist["req"] as? [String: Any] ?? [:]
            out.append(Notice(app: (plist["app"] as? String ?? "").lowercased(),
                              title: req["titl"] as? String ?? "",
                              subtitle: req["subt"] as? String ?? "",
                              body: req["body"] as? String ?? ""))
        }
        state = .ok
        return out
    }
}

// MARK: - Relógio

final class Clock {
    enum Link { case unknown, online(String), offline(String) }
    var link: Link = .unknown

    private func url(_ path: String) -> URL? { URL(string: "http://\(Prefs.address)\(path)") }

    func check(_ done: @escaping () -> Void) {
        guard let u = url("/api/state") else { link = .offline("endereço inválido"); done(); return }
        var r = URLRequest(url: u); r.timeoutInterval = 4
        URLSession.shared.dataTask(with: r) { data, resp, err in
            DispatchQueue.main.async {
                if let data = data, (resp as? HTTPURLResponse)?.statusCode == 200,
                   let j = try? JSONSerialization.jsonObject(with: data) as? [String: Any],
                   let st = j["status"] as? [String: Any] {
                    self.link = .online(st["fw"] as? String ?? "?")
                } else {
                    let msg = (err as NSError?).map { e -> String in
                        if e.code == NSURLErrorCannotFindHost || e.code == NSURLErrorDNSLookupFailed { return "não achei \(Prefs.address)" }
                        if e.code == NSURLErrorTimedOut { return "o relógio não respondeu" }
                        return e.localizedDescription
                    } ?? "resposta estranha"
                    self.link = .offline(msg)
                }
                done()
            }
        }.resume()
    }

    func send(src: String, title: String, msg: String, from: String, _ done: ((Bool) -> Void)? = nil) {
        guard let u = url("/api/notify") else { done?(false); return }
        var r = URLRequest(url: u); r.httpMethod = "POST"; r.timeoutInterval = 5
        r.setValue("application/json", forHTTPHeaderField: "Content-Type")
        let body: [String: Any] = ["src": src, "title": String(title.prefix(80)), "msg": String(msg.prefix(160)), "from": String(from.prefix(40)), "prio": 3]
        r.httpBody = try? JSONSerialization.data(withJSONObject: body)
        URLSession.shared.dataTask(with: r) { _, resp, _ in
            let ok = (resp as? HTTPURLResponse)?.statusCode == 200
            DispatchQueue.main.async { done?(ok) }
        }.resume()
    }
}

// MARK: - App

final class AppDelegate: NSObject, NSApplicationDelegate, NSMenuDelegate {
    let item = NSStatusBar.system.statusItem(withLength: NSStatusItem.variableLength)
    let db = NotificationDB()
    let clock = Clock()
    var pollTimer: Timer?, checkTimer: Timer?
    var last: String = "nenhum ainda"
    var sentToday = 0
    var recent: [String: Date] = [:]
    var panelWin: NSWindow?

    func applicationDidFinishLaunching(_ n: Notification) {
        item.button?.imagePosition = .imageLeft
        let menu = NSMenu(); menu.delegate = self; item.menu = menu
        pollTimer = Timer.scheduledTimer(withTimeInterval: 1.5, repeats: true) { [weak self] _ in self?.tick() }
        checkTimer = Timer.scheduledTimer(withTimeInterval: 30, repeats: true) { [weak self] _ in self?.clock.check { self?.refreshIcon() } }
        clock.check { self.refreshIcon() }
        tick()
        refreshIcon()
        // primeira vez sem permissão: explica o que ligar
        if case .noPermission = db.state, !UserDefaults.standard.bool(forKey: "askedPerm") {
            UserDefaults.standard.set(true, forKey: "askedPerm")
            DispatchQueue.main.asyncAfter(deadline: .now() + 1) { self.openPermissions() }
        }
    }

    // a cada 1,5 s: lê avisos novos e repassa os dos apps ligados
    func tick() {
        guard Prefs.enabled else { refreshIcon(); return }
        let items = db.poll()
        for n in items {
            guard let a = APPS.first(where: { $0.ids.contains(n.app) }), Prefs.appOn(a) else { continue }
            let key = "\(n.app)|\(n.title)|\(n.body)"
            if let t = recent[key], Date().timeIntervalSince(t) < 10 { continue }
            recent[key] = Date()
            let title = n.title.isEmpty ? a.name : n.title
            let from = (!n.subtitle.isEmpty && n.subtitle != title) ? n.subtitle : ""
            clock.send(src: a.src, title: title, msg: Prefs.showText ? n.body : "", from: from) { ok in
                if ok { self.sentToday += 1; self.last = "\(a.name): \(title) às \(Self.hm())" ; self.clock.link = .online(self.fwText) }
                else { self.last = "falhou: \(a.name), \(title) às \(Self.hm())"; self.clock.check { self.refreshIcon() } }
                self.refreshIcon()
            }
        }
        if recent.count > 300 { recent = recent.filter { Date().timeIntervalSince($0.value) < 60 } }
        refreshIcon()
    }

    var fwText: String { if case .online(let fw) = clock.link { return fw }; return "?" }
    static func hm() -> String { let f = DateFormatter(); f.dateFormat = "HH:mm"; return f.string(from: Date()) }

    enum Look { case on, paused, problem }
    var look: Look {
        if !Prefs.enabled { return .paused }
        if case .noPermission = db.state { return .problem }
        if case .offline = clock.link { return .problem }
        return .on
    }

    func refreshIcon() {
        let name: String, tip: String
        switch look {
        case .on: name = "clock.badge.checkmark"; tip = "Relógio Avisos: ligado"
        case .paused: name = "clock"; tip = "Relógio Avisos: pausado"
        case .problem: name = "clock.badge.exclamationmark"; tip = "Relógio Avisos: precisa de atenção"
        }
        let img = NSImage(systemSymbolName: name, accessibilityDescription: tip) ?? NSImage(systemSymbolName: "clock", accessibilityDescription: tip)
        img?.isTemplate = true
        item.button?.image = img
        item.button?.toolTip = tip
        item.button?.appearsDisabled = look == .paused
    }

    // MARK: menu (montado de novo a cada abertura, para mostrar o estado atual)
    func menuNeedsUpdate(_ menu: NSMenu) {
        menu.removeAllItems()
        let status: String
        switch look {
        case .on: status = "Ligado: repassando para \(Prefs.address)"
        case .paused: status = "Pausado"
        case .problem:
            if case .noPermission = db.state { status = "Falta permissão: Acesso Total ao Disco" }
            else if case .offline(let why) = clock.link { status = "Relógio fora do ar: \(why)" }
            else { status = "Precisa de atenção" }
        }
        menu.addItem(info(status, bold: true))
        if case .online(let fw) = clock.link { menu.addItem(info("Relógio conectado, firmware \(fw)")) }
        menu.addItem(info("Último: \(last)"))
        if sentToday > 0 { menu.addItem(info("\(sentToday) aviso(s) repassado(s) desde que abriu")) }
        menu.addItem(.separator())

        let toggle = NSMenuItem(title: "Repassar avisos", action: #selector(toggleEnabled), keyEquivalent: "")
        toggle.state = Prefs.enabled ? .on : .off; toggle.target = self; menu.addItem(toggle)

        let appsItem = NSMenuItem(title: "Apps", action: nil, keyEquivalent: "")
        let sub = NSMenu()
        for (i, a) in APPS.enumerated() {
            let mi = NSMenuItem(title: a.name, action: #selector(toggleApp(_:)), keyEquivalent: "")
            mi.tag = i; mi.target = self; mi.state = Prefs.appOn(a) ? .on : .off; sub.addItem(mi)
        }
        appsItem.submenu = sub; menu.addItem(appsItem)

        let txt = NSMenuItem(title: "Mostrar o texto da mensagem", action: #selector(toggleText), keyEquivalent: "")
        txt.state = Prefs.showText ? .on : .off; txt.target = self; menu.addItem(txt)
        menu.addItem(.separator())

        menu.addItem(action("Enviar aviso de teste", #selector(sendTest)))
        menu.addItem(action("Configurações do relógio…", #selector(openPanel), key: ","))
        menu.addItem(action("Abrir o painel no navegador", #selector(openPanelBrowser)))
        menu.addItem(action("Endereço do relógio: \(Prefs.address)…", #selector(setAddress)))
        menu.addItem(.separator())

        let login = NSMenuItem(title: "Abrir ao iniciar sessão", action: #selector(toggleLogin), keyEquivalent: "")
        login.state = SMAppService.mainApp.status == .enabled ? .on : .off; login.target = self; menu.addItem(login)
        menu.addItem(action("Permissões do macOS…", #selector(openPermissions)))
        menu.addItem(.separator())
        menu.addItem(action("Sair do Relógio Avisos", #selector(quit), key: "q"))
    }

    func info(_ t: String, bold: Bool = false) -> NSMenuItem {
        let mi = NSMenuItem(title: t, action: nil, keyEquivalent: ""); mi.isEnabled = false
        if bold { mi.attributedTitle = NSAttributedString(string: t, attributes: [.font: NSFont.boldSystemFont(ofSize: 13)]) }
        return mi
    }
    func action(_ t: String, _ sel: Selector, key: String = "") -> NSMenuItem {
        let mi = NSMenuItem(title: t, action: sel, keyEquivalent: key); mi.target = self; return mi
    }

    @objc func toggleEnabled() { Prefs.enabled.toggle(); refreshIcon() }
    @objc func toggleText() { Prefs.showText.toggle() }
    @objc func toggleApp(_ s: NSMenuItem) { let a = APPS[s.tag]; Prefs.setApp(a, !Prefs.appOn(a)) }
    @objc func openPanelBrowser() { if let u = URL(string: "http://\(Prefs.address)") { NSWorkspace.shared.open(u) } }
    // janela própria com o painel do relógio: as mesmas configurações do site, sempre na versão do firmware
    @objc func openPanel() {
        guard let u = URL(string: "http://\(Prefs.address)") else { return }
        if panelWin == nil {
            let w = NSWindow(contentRect: NSRect(x: 0, y: 0, width: 520, height: 760),
                             styleMask: [.titled, .closable, .resizable, .miniaturizable], backing: .buffered, defer: false)
            w.title = "Relógio Construtor: configurações"
            w.isReleasedWhenClosed = false
            w.minSize = NSSize(width: 380, height: 480)
            let cfg = WKWebViewConfiguration()
            cfg.websiteDataStore = .nonPersistent()
            w.contentView = WKWebView(frame: w.contentView!.bounds, configuration: cfg)
            w.center(); w.setFrameAutosaveName("PainelRelogio")
            panelWin = w
        }
        (panelWin?.contentView as? WKWebView)?.load(URLRequest(url: u, cachePolicy: .reloadIgnoringLocalCacheData, timeoutInterval: 8))
        NSApp.activate(ignoringOtherApps: true)
        panelWin?.makeKeyAndOrderFront(nil)
    }
    @objc func quit() { NSApp.terminate(nil) }

    @objc func sendTest() {
        clock.send(src: "teams", title: "Teste do Mac", msg: "Se apareceu no relógio, está tudo certo", from: "Relógio Avisos") { ok in
            if ok { self.clock.link = .online(self.fwText); self.clock.check { self.refreshIcon() } }
            self.alert(ok ? "Aviso de teste enviado" : "Não consegui falar com o relógio",
                       ok ? "Confira a tela do relógio." :
                            "Confira se o relógio está ligado no mesmo Wi-Fi e se o endereço \(Prefs.address) está certo. Na primeira vez, o macOS pergunta se o app pode acessar a rede local: responda Permitir (ou ligue em Ajustes do Sistema > Privacidade e Segurança > Rede Local).")
        }
    }

    @objc func setAddress() {
        let a = NSAlert(); a.messageText = "Endereço do relógio"
        a.informativeText = "Use relogio.local ou o IP que aparece em Ajustes no relógio (ex.: 192.168.0.37)."
        let f = NSTextField(frame: NSRect(x: 0, y: 0, width: 240, height: 24)); f.stringValue = Prefs.address
        a.accessoryView = f; a.addButton(withTitle: "Salvar"); a.addButton(withTitle: "Cancelar")
        NSApp.activate(ignoringOtherApps: true)
        if a.runModal() == .alertFirstButtonReturn {
            let v = f.stringValue.trimmingCharacters(in: .whitespaces)
                .replacingOccurrences(of: "http://", with: "").trimmingCharacters(in: CharacterSet(charactersIn: "/"))
            if !v.isEmpty { Prefs.address = v; clock.link = .unknown; clock.check { self.refreshIcon() } }
        }
    }

    @objc func toggleLogin() {
        do {
            if SMAppService.mainApp.status == .enabled { try SMAppService.mainApp.unregister() }
            else { try SMAppService.mainApp.register() }
        } catch {
            alert("Não deu para mudar", "Mova o app para a pasta Aplicativos e tente de novo. (\(error.localizedDescription))")
        }
    }

    @objc func openPermissions() {
        let a = NSAlert(); a.messageText = "Duas permissões"
        a.informativeText = "1. Acesso Total ao Disco: ligue \"Relógio Avisos\". É o que deixa o app ler os avisos que chegam no Mac.\n\n2. Rede Local: ligue \"Relógio Avisos\". É o que deixa o app falar com o relógio.\n\nDepois de ligar, saia do app pelo menu e abra de novo."
        a.addButton(withTitle: "Abrir Acesso Total ao Disco"); a.addButton(withTitle: "Abrir Rede Local"); a.addButton(withTitle: "Fechar")
        NSApp.activate(ignoringOtherApps: true)
        switch a.runModal() {
        case .alertFirstButtonReturn: openSettings("Privacy_AllFiles")
        case .alertSecondButtonReturn: openSettings("Privacy_LocalNetwork")
        default: break
        }
    }
    func openSettings(_ anchor: String) {
        if let u = URL(string: "x-apple.systempreferences:com.apple.preference.security?\(anchor)") { NSWorkspace.shared.open(u) }
    }

    func alert(_ title: String, _ text: String) {
        let a = NSAlert(); a.messageText = title; a.informativeText = text
        NSApp.activate(ignoringOtherApps: true); a.runModal()
    }
}

let app = NSApplication.shared
let delegate = AppDelegate()
app.delegate = delegate
app.setActivationPolicy(.accessory)   // só na barra de menus, sem ícone no Dock
app.run()
