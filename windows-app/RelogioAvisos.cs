// Relógio Avisos para Windows: ícone perto do relógio do Windows que repassa para o Relógio Construtor
// os avisos do Teams, do WhatsApp (e de outros apps escolhidos) que chegam no computador.
// Só lê os avisos e manda pela rede local para http://<relógio>/api/notify. Nada sai da sua casa.
//
// Compilar: dois cliques em compilar.bat (usa o compilador que já vem no Windows 10 e 11).
// O código fica em C# 5 de propósito, que é a versão que esse compilador entende.

using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Linq;
using System.Net;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows.Forms;
using System.Xml;

[assembly: AssemblyTitle("Relógio Avisos")]
[assembly: AssemblyProduct("Relógio Construtor")]
[assembly: AssemblyVersion("1.0.0.0")]

namespace RelogioAvisos
{
    // ---------- Apps conhecidos ----------

    // Marcas: pedaços do identificador do app no Windows (AUMID). Se um deles aparecer, é aquele app.
    class AppDef
    {
        public string Key, Name, Src; public string[] Marcas; public bool Ligado;
        public AppDef(string key, string name, string src, bool ligado, params string[] marcas)
        { Key = key; Name = name; Src = src; Ligado = ligado; Marcas = marcas; }

        public static readonly AppDef[] Todos = {
            new AppDef("teams", "Microsoft Teams", "teams", true, "msteams", "microsoftteams", "com.squirrel.teams"),
            new AppDef("whatsapp", "WhatsApp", "whatsapp", true, "whatsapp"),
            new AppDef("outlook", "Outlook", "email", false, "outlook"),
            new AppDef("mail", "Email do Windows", "email", false, "windowslive.mail", "windowscommunicationsapps_8wekyb3d8bbwe!microsoft.windowslive.mail"),
            new AppDef("slack", "Slack", "chat", false, "slack"),
            new AppDef("telegram", "Telegram", "chat", false, "telegram"),
            new AppDef("calendar", "Calendário", "agenda", false, "windowslive.calendar"),
        };

        public static AppDef Achar(string id)
        {
            string s = (id ?? "").ToLowerInvariant();
            return Todos.FirstOrDefault(a => a.Marcas.Any(m => s.Contains(m)));
        }
    }

    class Aviso { public string App = "", Nome = "", Titulo = "", Texto = ""; }

    // ---------- Ajustes, em %APPDATA%\RelogioAvisos\ajustes.json ----------

    class Ajustes
    {
        public string Endereco = "relogio.local";
        public string Fonte = "auto";                       // auto, windows ou arquivo
        public bool Repassar = true, MostrarTexto = true;
        public Dictionary<string, bool> Apps = new Dictionary<string, bool>();
        public Dictionary<string, string> Vistos = new Dictionary<string, string>();   // outros apps que já avisaram: id e nome

        // RELOGIO_AVISOS_PASTA guarda os ajustes em outro lugar; serve para testar o programa.
        public static string Pasta { get { return Environment.GetEnvironmentVariable("RELOGIO_AVISOS_PASTA") ?? Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "RelogioAvisos"); } }
        static string Arquivo { get { return Path.Combine(Pasta, "ajustes.json"); } }

        public static Ajustes Ler()
        {
            try { return new JavaScriptSerializer().Deserialize<Ajustes>(File.ReadAllText(Arquivo)) ?? new Ajustes(); }
            catch (Exception) { return new Ajustes(); }
        }
        public void Salvar()
        {
            try { Directory.CreateDirectory(Pasta); File.WriteAllText(Arquivo, new JavaScriptSerializer().Serialize(this)); }
            catch (Exception) { }                           // sem permissão de escrita: vale só até fechar
        }
        public bool AppLigado(string chave, bool padrao) { bool v; return Apps.TryGetValue(chave, out v) ? v : padrao; }

        public static string LimparEndereco(string v)
        {
            v = (v ?? "").Trim();
            foreach (string p in new[] { "http://", "https://" }) if (v.StartsWith(p, StringComparison.OrdinalIgnoreCase)) v = v.Substring(p.Length);
            int barra = v.IndexOf('/'); if (barra >= 0) v = v.Substring(0, barra);
            return v.Trim();
        }
    }

    // ---------- De onde vêm os avisos ----------

    class SemPermissao : Exception { }

    interface IFonte { string Nome { get; } Task<List<Aviso>> Novos(); }

    // Caminho oficial do Windows: UserNotificationListener. Pede permissão ao usuário.
    class FonteWindows : IFonte
    {
        HashSet<string> vistos;
        public string Nome { get { return "central de notificações"; } }

        // Espera uma operação do Windows sem depender de bibliotecas extras.
        static async Task<T> Esperar<T>(Windows.Foundation.IAsyncOperation<T> op)
        {
            while (op.Status == Windows.Foundation.AsyncStatus.Started) await Task.Delay(40);
            return op.GetResults();
        }

        public async Task<List<Aviso>> Novos()
        {
            var ouvinte = Windows.UI.Notifications.Management.UserNotificationListener.Current;
            var acesso = ouvinte.GetAccessStatus();
            if (acesso == Windows.UI.Notifications.Management.UserNotificationListenerAccessStatus.Unspecified)
                acesso = await Esperar(ouvinte.RequestAccessAsync());
            if (acesso != Windows.UI.Notifications.Management.UserNotificationListenerAccessStatus.Allowed) throw new SemPermissao();

            var lista = await Esperar(ouvinte.GetNotificationsAsync(Windows.UI.Notifications.NotificationKinds.Toast));
            var agora = new HashSet<string>(); var saida = new List<Aviso>();
            foreach (var n in lista)
            {
                string chave = n.Id + "|" + n.CreationTime.UtcTicks;
                agora.Add(chave);
                if (vistos == null || vistos.Contains(chave)) continue;    // na primeira vez só marca onde está
                var a = new Aviso();
                try { a.App = n.AppInfo.AppUserModelId ?? ""; a.Nome = n.AppInfo.DisplayInfo.DisplayName ?? ""; } catch (Exception) { }
                if (a.App == "") a.App = a.Nome;
                try
                {
                    var bloco = n.Notification.Visual.GetBinding(Windows.UI.Notifications.KnownNotificationBindings.ToastGeneric);
                    if (bloco != null)
                    {
                        var textos = bloco.GetTextElements().Select(t => t.Text ?? "").Where(t => t != "").ToList();
                        if (textos.Count > 0) a.Titulo = textos[0];
                        a.Texto = string.Join(" ", textos.Skip(1));
                    }
                }
                catch (Exception) { }
                saida.Add(a);
            }
            vistos = agora;
            return saida;
        }
    }

    // Plano B: o arquivo onde o próprio Windows guarda os avisos do usuário. Aberto somente para leitura.
    class FonteArquivo : IFonte
    {
        long ultimo = -1;
        public string Nome { get { return "arquivo de notificações"; } }

        // RELOGIO_AVISOS_BANCO aponta para outro arquivo; serve para testar o programa.
        static string Banco
        {
            get
            {
                return Environment.GetEnvironmentVariable("RELOGIO_AVISOS_BANCO") ??
                    Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), @"Microsoft\Windows\Notifications\wpndatabase.db");
            }
        }

        public Task<List<Aviso>> Novos() { return Task.Run(() => Ler()); }

        List<Aviso> Ler()
        {
            if (!File.Exists(Banco)) throw new FileNotFoundException("não achei o arquivo de notificações do Windows");
            try { return Consultar(Banco); }
            catch (ErroSqlite) { }                          // ocupado ou travado: tenta numa cópia
            string dir = Path.Combine(Path.GetTempPath(), "RelogioAvisos-" + Process.GetCurrentProcess().Id);
            Directory.CreateDirectory(dir);
            try
            {
                foreach (string fim in new[] { "", "-wal" })
                {
                    if (!File.Exists(Banco + fim)) continue;
                    using (var de = new FileStream(Banco + fim, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
                    using (var para = File.Create(Path.Combine(dir, "copia.db" + fim))) de.CopyTo(para);
                }
                return Consultar(Path.Combine(dir, "copia.db"));
            }
            finally { try { Directory.Delete(dir, true); } catch (IOException) { } }
        }

        List<Aviso> Consultar(string caminho)
        {
            var saida = new List<Aviso>();
            using (var db = new Sqlite(caminho))
            {
                if (ultimo < 0)
                {
                    db.Cada("SELECT IFNULL(MAX(ArrivalTime),0) FROM Notification", null, l => ultimo = l.Inteiro(0));
                    return saida;                           // na primeira vez só marca onde está
                }
                db.Cada("SELECT n.ArrivalTime, h.PrimaryId, n.Payload FROM Notification n JOIN NotificationHandler h ON h.RecordId = n.HandlerId " +
                        "WHERE n.Type = 'toast' AND n.ArrivalTime > ? ORDER BY n.ArrivalTime", ultimo, l =>
                {
                    ultimo = Math.Max(ultimo, l.Inteiro(0));
                    var a = DoXml(l.Bytes(2));
                    if (a == null) return;
                    a.App = l.Texto(1); a.Nome = a.App;
                    saida.Add(a);
                });
            }
            return saida;
        }

        public static Aviso DoXml(byte[] dados)
        {
            try
            {
                var doc = new XmlDocument { XmlResolver = null };
                var regras = new XmlReaderSettings { DtdProcessing = DtdProcessing.Prohibit, XmlResolver = null };
                using (var r = XmlReader.Create(new StringReader(Encoding.UTF8.GetString(dados).Trim('\0', '\uFEFF')), regras)) doc.Load(r);
                var textos = doc.SelectNodes("/toast/visual/binding[1]//text[not(@placement='attribution')]").Cast<XmlNode>()
                                .Select(t => t.InnerText.Trim()).Where(t => t != "").ToList();
                return new Aviso { Titulo = textos.Count > 0 ? textos[0] : "", Texto = string.Join(" ", textos.Skip(1)) };
            }
            catch (XmlException) { return null; }
        }
    }

    class ErroSqlite : Exception { public ErroSqlite(string m) : base(m) { } }

    // O mínimo do SQLite que já vem no Windows (winsqlite3.dll)
    class Sqlite : IDisposable
    {
        const string Dll = "winsqlite3.dll"; const int Ok = 0, Linha = 100, Fim = 101, SomenteLeitura = 1;
        [DllImport(Dll)] static extern int sqlite3_open_v2(byte[] nome, out IntPtr db, int modo, IntPtr vfs);
        [DllImport(Dll)] static extern int sqlite3_close(IntPtr db);
        [DllImport(Dll)] static extern int sqlite3_busy_timeout(IntPtr db, int ms);
        [DllImport(Dll)] static extern int sqlite3_prepare_v2(IntPtr db, byte[] sql, int n, out IntPtr st, IntPtr resto);
        [DllImport(Dll)] static extern int sqlite3_bind_int64(IntPtr st, int i, long v);
        [DllImport(Dll)] static extern int sqlite3_step(IntPtr st);
        [DllImport(Dll)] static extern int sqlite3_finalize(IntPtr st);
        [DllImport(Dll)] static extern long sqlite3_column_int64(IntPtr st, int c);
        [DllImport(Dll)] static extern IntPtr sqlite3_column_blob(IntPtr st, int c);
        [DllImport(Dll)] static extern int sqlite3_column_bytes(IntPtr st, int c);

        IntPtr db;
        static byte[] C(string s) { return Encoding.UTF8.GetBytes(s + "\0"); }

        public Sqlite(string caminho)
        {
            int rc = sqlite3_open_v2(C(caminho), out db, SomenteLeitura, IntPtr.Zero);
            if (rc != Ok) { Dispose(); throw new ErroSqlite("não consegui abrir (" + rc + ")"); }
            sqlite3_busy_timeout(db, 1000);
        }

        public class Registro
        {
            readonly IntPtr st; public Registro(IntPtr s) { st = s; }
            public long Inteiro(int c) { return sqlite3_column_int64(st, c); }
            public byte[] Bytes(int c)
            {
                IntPtr p = sqlite3_column_blob(st, c); var b = new byte[p == IntPtr.Zero ? 0 : sqlite3_column_bytes(st, c)];
                if (b.Length > 0) Marshal.Copy(p, b, 0, b.Length);
                return b;
            }
            public string Texto(int c) { return Encoding.UTF8.GetString(Bytes(c)); }
        }

        public void Cada(string sql, long? valor, Action<Registro> fazer)
        {
            IntPtr st;
            int rc = sqlite3_prepare_v2(db, C(sql), -1, out st, IntPtr.Zero);
            if (rc != Ok) throw new ErroSqlite("consulta recusada (" + rc + ")");
            try
            {
                if (valor.HasValue) sqlite3_bind_int64(st, 1, valor.Value);
                var l = new Registro(st);
                while ((rc = sqlite3_step(st)) == Linha) fazer(l);
                if (rc != Fim) throw new ErroSqlite("leitura interrompida (" + rc + ")");
            }
            finally { sqlite3_finalize(st); }
        }
        public void Dispose() { if (db != IntPtr.Zero) { sqlite3_close(db); db = IntPtr.Zero; } }
    }

    // ---------- Conversa com o relógio ----------

    class Relogio
    {
        public string Firmware, Erro;                       // Erro nulo e Firmware preenchido: conectado
        readonly Ajustes aj;
        public Relogio(Ajustes a) { aj = a; }

        static string Pedir(string url, string corpo)
        {
            var r = (HttpWebRequest)WebRequest.Create(url);
            r.Proxy = null; r.Timeout = 5000; r.ReadWriteTimeout = 5000; r.KeepAlive = false; r.ServicePoint.Expect100Continue = false;
            if (corpo != null)
            {
                byte[] b = Encoding.UTF8.GetBytes(corpo);
                r.Method = "POST"; r.ContentType = "application/json"; r.ContentLength = b.Length;
                using (var s = r.GetRequestStream()) s.Write(b, 0, b.Length);
            }
            using (var resp = r.GetResponse())
            using (var leitor = new StreamReader(resp.GetResponseStream(), Encoding.UTF8)) return leitor.ReadToEnd();
        }

        string Explicar(Exception e)
        {
            var w = e as WebException;
            if (w != null && w.Status == WebExceptionStatus.NameResolutionFailure) return "não achei " + aj.Endereco;
            if (w != null && (w.Status == WebExceptionStatus.Timeout || w.Status == WebExceptionStatus.ConnectFailure)) return "o relógio não respondeu";
            return "resposta estranha";
        }

        public async Task Conferir()
        {
            string url = "http://" + aj.Endereco + "/api/state";
            try
            {
                string txt = await Task.Run(() => Pedir(url, null));
                var j = (Dictionary<string, object>)new JavaScriptSerializer { MaxJsonLength = 1 << 22 }.DeserializeObject(txt);
                Firmware = Convert.ToString(((Dictionary<string, object>)j["status"])["fw"]); Erro = null;
            }
            catch (Exception e) { Erro = Explicar(e); }
        }

        static string Cortar(string s, int n) { s = s ?? ""; return s.Length <= n ? s : s.Substring(0, char.IsHighSurrogate(s[n - 1]) ? n - 1 : n); }

        public async Task<bool> Mandar(string src, string titulo, string texto, string de)
        {
            string url = "http://" + aj.Endereco + "/api/notify";
            string corpo = new JavaScriptSerializer().Serialize(new Dictionary<string, object> {
                { "src", src }, { "title", Cortar(titulo, 80) }, { "msg", Cortar(texto, 160) }, { "from", Cortar(de, 40) }, { "prio", 3 } });
            try { await Task.Run(() => Pedir(url, corpo)); Erro = null; return true; }
            catch (Exception e) { Erro = Explicar(e); return false; }
        }
    }

    // ---------- Ícone e menu ----------

    class Programa : ApplicationContext
    {
        const string ChaveInicio = @"Software\Microsoft\Windows\CurrentVersion\Run", NomeInicio = "RelogioAvisos";
        readonly Ajustes aj = Ajustes.Ler();
        readonly Relogio relogio;
        readonly NotifyIcon icone = new NotifyIcon();
        readonly ContextMenuStrip menu = new ContextMenuStrip();
        readonly System.Windows.Forms.Timer leitura = new System.Windows.Forms.Timer { Interval = 1500 };
        readonly System.Windows.Forms.Timer conferencia = new System.Windows.Forms.Timer { Interval = 30000 };
        readonly Dictionary<string, DateTime> recentes = new Dictionary<string, DateTime>();
        IFonte fonte; string problema; bool negado, lendo; int enviados; string ultimo = "nenhum ainda", desenho;

        public Programa()
        {
            relogio = new Relogio(aj);
            EscolherFonte();
            icone.ContextMenuStrip = menu; icone.Visible = true;
            icone.DoubleClick += (s, e) => AbrirPainel();
            menu.Opening += (s, e) => { MontarMenu(); e.Cancel = false; };
            leitura.Tick += async (s, e) => await Ler();
            conferencia.Tick += async (s, e) => { await relogio.Conferir(); Atualizar(); };
            Atualizar(); leitura.Start(); conferencia.Start();
            Comecar();
        }
        async void Comecar() { await relogio.Conferir(); Atualizar(); }

        void EscolherFonte() { fonte = aj.Fonte == "arquivo" ? (IFonte)new FonteArquivo() : new FonteWindows(); problema = null; negado = false; }

        async Task Ler()
        {
            if (lendo || !aj.Repassar) return;
            lendo = true;
            var usada = fonte;
            try
            {
                var novos = await usada.Novos();
                if (usada == fonte) { problema = null; negado = false; }
                foreach (var a in novos) if (aj.Repassar) await Repassar(a);
            }
            catch (SemPermissao) { if (usada == fonte) { negado = true; problema = "falta permissão para ler os avisos"; } }
            catch (Exception e)
            {
                // O Windows não oferece a central a este programa: no automático, passa para o arquivo.
                // Permissão negada pelo usuário não cai aqui: nesse caso o programa para e avisa.
                if (usada == fonte)
                {
                    if (usada is FonteWindows && aj.Fonte == "auto") fonte = new FonteArquivo();
                    else problema = "não consegui ler os avisos (" + e.Message + ")";
                }
            }
            finally { lendo = false; }
            Atualizar();
        }

        async Task Repassar(Aviso a)
        {
            var def = AppDef.Achar(a.App) ?? AppDef.Achar(a.Nome);
            if (def == null)
            {
                if (a.App != "" && !aj.Vistos.ContainsKey(a.App) && aj.Vistos.Count < 40) { aj.Vistos[a.App] = a.Nome == "" ? a.App : a.Nome; aj.Salvar(); }
                if (!aj.AppLigado(a.App, false)) return;
            }
            else if (!aj.AppLigado(def.Key, def.Ligado)) return;

            string chave = a.App + "|" + a.Titulo + "|" + a.Texto; DateTime quando;
            if (recentes.TryGetValue(chave, out quando) && (DateTime.UtcNow - quando).TotalSeconds < 10) return;
            recentes[chave] = DateTime.UtcNow;
            if (recentes.Count > 300) foreach (var k in recentes.Where(p => (DateTime.UtcNow - p.Value).TotalSeconds > 60).Select(p => p.Key).ToList()) recentes.Remove(k);

            string nome = def != null ? def.Name : a.Nome, titulo = a.Titulo == "" ? nome : a.Titulo;
            bool ok = await relogio.Mandar(def != null ? def.Src : "aviso", titulo, aj.MostrarTexto ? a.Texto : "", "");
            if (ok) enviados++;
            ultimo = (ok ? "" : "falhou: ") + nome + ", " + titulo + " às " + DateTime.Now.ToString("HH:mm");
        }

        // ----- aparência -----

        string Situacao { get { return !aj.Repassar ? "pausado" : problema != null || relogio.Erro != null ? "problema" : "ligado"; } }

        void Atualizar()
        {
            string s = Situacao;
            if (s == desenho) return;
            desenho = s;
            var antigo = icone.Icon;
            icone.Icon = Desenhar(s);
            icone.Text = "Relógio Avisos: " + (s == "problema" ? "precisa de atenção" : s);
            if (antigo != null) antigo.Dispose();
        }

        [DllImport("user32.dll")] static extern bool DestroyIcon(IntPtr h);

        static Icon Desenhar(string situacao)
        {
            using (var b = new Bitmap(32, 32))
            {
                using (var g = Graphics.FromImage(b))
                using (var fundo = new SolidBrush(situacao == "pausado" ? Color.Gray : Color.FromArgb(255, 198, 30)))
                using (var ponteiro = new Pen(Color.FromArgb(20, 24, 40), 3f) { StartCap = LineCap.Round, EndCap = LineCap.Round })
                using (var sinal = new SolidBrush(situacao == "problema" ? Color.FromArgb(235, 60, 60) : Color.FromArgb(40, 190, 90)))
                {
                    g.SmoothingMode = SmoothingMode.AntiAlias;
                    g.FillEllipse(fundo, 1, 1, 29, 29);
                    g.DrawLine(ponteiro, 15.5f, 7, 15.5f, 16); g.DrawLine(ponteiro, 15.5f, 16, 21, 19);
                    if (situacao != "pausado") { g.FillEllipse(Brushes.White, 18, 18, 14, 14); g.FillEllipse(sinal, 20, 20, 10, 10); }
                }
                IntPtr h = b.GetHicon();
                try { using (var temp = Icon.FromHandle(h)) return (Icon)temp.Clone(); }
                finally { DestroyIcon(h); }
            }
        }

        // ----- menu, montado de novo a cada abertura para mostrar o estado atual -----

        void Info(string t, bool forte = false)
        { menu.Items.Add(new ToolStripMenuItem(Escapar(t)) { Enabled = false, Font = new Font(menu.Font, forte ? FontStyle.Bold : FontStyle.Regular) }); }
        static string Escapar(string t) { return (t.Length > 90 ? t.Substring(0, 90) + "…" : t).Replace("&", "&&"); }
        static ToolStripMenuItem Item(string t, bool marcado, Action fazer)
        { var i = new ToolStripMenuItem(Escapar(t)) { Checked = marcado }; i.Click += (s, e) => fazer(); return i; }
        void Linha() { menu.Items.Add(new ToolStripSeparator()); }

        void MontarMenu()
        {
            menu.Items.Clear();
            string s = Situacao;
            Info(s == "ligado" ? "Ligado: repassando para " + aj.Endereco : s == "pausado" ? "Pausado" :
                 problema != null ? "Atenção: " + problema : "Relógio fora do ar: " + relogio.Erro, true);
            if (relogio.Erro == null && relogio.Firmware != null) Info("Relógio conectado, firmware " + relogio.Firmware);
            Info("Último: " + ultimo);
            if (enviados > 0) Info(enviados + " aviso(s) repassado(s) desde que abriu");
            if (negado) menu.Items.Add(Item("Liberar a leitura de avisos no Windows…", false, () => Abrir("ms-settings:privacy-notifications")));
            Linha();

            menu.Items.Add(Item("Repassar avisos", aj.Repassar, () => { aj.Repassar = !aj.Repassar; aj.Salvar(); if (aj.Repassar) EscolherFonte(); Atualizar(); }));
            var apps = new ToolStripMenuItem("Apps");
            foreach (var d in AppDef.Todos) { var a = d; apps.DropDownItems.Add(Item(a.Name, aj.AppLigado(a.Key, a.Ligado), () => Trocar(a.Key, a.Ligado))); }
            if (aj.Vistos.Count > 0)
            {
                apps.DropDownItems.Add(new ToolStripSeparator());
                apps.DropDownItems.Add(new ToolStripMenuItem("Outros que já avisaram") { Enabled = false });
                foreach (var v in aj.Vistos) { string id = v.Key; apps.DropDownItems.Add(Item(v.Value, aj.AppLigado(id, false), () => Trocar(id, false))); }
            }
            menu.Items.Add(apps);
            menu.Items.Add(Item("Mostrar o texto da mensagem", aj.MostrarTexto, () => { aj.MostrarTexto = !aj.MostrarTexto; aj.Salvar(); }));
            var ler = new ToolStripMenuItem("Ler os avisos por");
            foreach (var par in new[] { new[] { "auto", "Automático (agora: " + fonte.Nome + ")" }, new[] { "windows", "Central de notificações" }, new[] { "arquivo", "Arquivo de notificações" } })
            { string id = par[0]; ler.DropDownItems.Add(Item(par[1], aj.Fonte == id, () => { aj.Fonte = id; aj.Salvar(); EscolherFonte(); Atualizar(); })); }
            menu.Items.Add(ler);
            Linha();

            menu.Items.Add(Item("Enviar aviso de teste", false, Testar));
            menu.Items.Add(Item("Configurações do relógio…", false, AbrirPainel));
            menu.Items.Add(Item("Endereço do relógio: " + aj.Endereco + "…", false, TrocarEndereco));
            Linha();
            menu.Items.Add(Item("Abrir junto com o Windows", AbreNoInicio(), TrocarInicio));
            menu.Items.Add(Item("Diagnóstico…", false, async () => Abrir(await Diagnostico(aj))));
            menu.Items.Add(Item("Sair do Relógio Avisos", false, Sair));
        }

        void Trocar(string chave, bool padrao) { aj.Apps[chave] = !aj.AppLigado(chave, padrao); aj.Salvar(); }

        // ----- ações -----

        // Anota o que funciona neste computador, para pedir ajuda. Não inclui o conteúdo de nenhum aviso.
        static async Task<string> Diagnostico(Ajustes aj)
        {
            var t = new StringBuilder("Relógio Avisos " + Assembly.GetExecutingAssembly().GetName().Version + "\r\nWindows " + Environment.OSVersion.Version + "\r\n");
            foreach (var f in new IFonte[] { new FonteWindows(), new FonteArquivo() })
            {
                string r;
                try { await f.Novos(); r = "funciona"; }
                catch (SemPermissao) { r = "sem permissão"; }
                catch (Exception e) { r = "não funciona: " + e.GetType().Name + ", " + e.Message; }
                t.Append("Leitura por " + f.Nome + ": " + r + "\r\n");
            }
            var rel = new Relogio(aj); await rel.Conferir();
            t.Append("Relógio: " + (rel.Erro ?? "conectado, firmware " + rel.Firmware) + "\r\n");
            Directory.CreateDirectory(Ajustes.Pasta);
            string arq = Path.Combine(Ajustes.Pasta, "diagnostico.txt");
            File.WriteAllText(arq, t.ToString(), Encoding.UTF8);
            return arq;
        }

        static void Abrir(string alvo)
        {
            try { Process.Start(new ProcessStartInfo(alvo) { UseShellExecute = true }); }
            catch (Exception e) { MessageBox.Show("Não consegui abrir " + alvo + "\n" + e.Message, "Relógio Avisos"); }
        }
        void AbrirPainel() { Abrir("http://" + aj.Endereco); }

        async void Testar()
        {
            bool ok = await relogio.Mandar("teams", "Teste do Windows", "Se apareceu no relógio, está tudo certo", "Relógio Avisos");
            if (ok) await relogio.Conferir();
            Atualizar();
            MessageBox.Show(ok ? "Aviso de teste enviado. Confira a tela do relógio." :
                "Não consegui falar com o relógio.\n\nConfira se ele está ligado e no mesmo Wi-Fi deste computador. Se o endereço " + aj.Endereco +
                " não funcionar, use o IP que aparece na tela Ajustes do relógio.", "Relógio Avisos", MessageBoxButtons.OK, ok ? MessageBoxIcon.Information : MessageBoxIcon.Warning);
        }

        async void TrocarEndereco()
        {
            using (var f = new Form { Text = "Endereço do relógio", FormBorderStyle = FormBorderStyle.FixedDialog, StartPosition = FormStartPosition.CenterScreen, MinimizeBox = false, MaximizeBox = false, AutoScaleMode = AutoScaleMode.Font, ClientSize = new Size(380, 130), TopMost = true })
            {
                var txt = new Label { Text = "Use relogio.local ou o IP que aparece em Ajustes no relógio\n(ex.: 192.168.0.37).", Location = new Point(14, 12), Size = new Size(352, 36) };
                var campo = new TextBox { Text = aj.Endereco, Location = new Point(14, 54), Width = 352 };
                var ok = new Button { Text = "Salvar", DialogResult = DialogResult.OK, Location = new Point(196, 90), Width = 80 };
                var nao = new Button { Text = "Cancelar", DialogResult = DialogResult.Cancel, Location = new Point(286, 90), Width = 80 };
                f.Controls.AddRange(new Control[] { txt, campo, ok, nao }); f.AcceptButton = ok; f.CancelButton = nao;
                if (f.ShowDialog() != DialogResult.OK) return;
                string v = Ajustes.LimparEndereco(campo.Text);
                if (v == "" || Uri.CheckHostName(v.Split(':')[0]) == UriHostNameType.Unknown) { MessageBox.Show("Esse endereço não parece certo.", "Relógio Avisos"); return; }
                aj.Endereco = v; aj.Salvar();
            }
            relogio.Firmware = null; await relogio.Conferir(); Atualizar();
        }

        static bool AbreNoInicio()
        {
            using (var k = Microsoft.Win32.Registry.CurrentUser.OpenSubKey(ChaveInicio)) return k != null && k.GetValue(NomeInicio) != null;
        }
        static void TrocarInicio()
        {
            using (var k = Microsoft.Win32.Registry.CurrentUser.CreateSubKey(ChaveInicio))
                if (k.GetValue(NomeInicio) != null) k.DeleteValue(NomeInicio); else k.SetValue(NomeInicio, "\"" + Application.ExecutablePath + "\"");
        }

        void Sair() { leitura.Stop(); conferencia.Stop(); icone.Visible = false; icone.Dispose(); ExitThread(); }

        [STAThread]
        static void Main(string[] args)
        {
            if (args.Contains("--diagnostico")) { Task.Run(() => Diagnostico(Ajustes.Ler())).Wait(20000); return; }
            bool primeiro;
            using (new Mutex(true, "RelogioAvisos-Tiudiy", out primeiro))
            {
                if (!primeiro) { MessageBox.Show("O Relógio Avisos já está aberto. Procure o ícone amarelo perto do relógio do Windows.", "Relógio Avisos"); return; }
                Application.EnableVisualStyles();
                Application.SetCompatibleTextRenderingDefault(false);
                Application.Run(new Programa());
            }
        }
    }
}
