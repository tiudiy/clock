"""Testa o RelogioAvisos.exe com um relógio de mentira e um arquivo de notificações de mentira.
Uso:  python teste.py [caminho do exe]      (no Linux roda pelo mono)
"""
import http.server, json, os, sqlite3, subprocess, sys, tempfile, threading, time

exe = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "pronto", "RelogioAvisos.exe"))
recebidos = []


class Relogio(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def responder(self, corpo):
        self.send_response(200); self.send_header("Content-Type", "application/json"); self.send_header("Content-Length", str(len(corpo))); self.end_headers(); self.wfile.write(corpo)
    def do_GET(self): self.responder(b'{"status":{"fw":"teste"}}')
    def do_POST(self):
        j = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        recebidos.append((j["src"], j["title"], j["msg"])); self.responder(b'{"ok":true}')


srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Relogio)
threading.Thread(target=srv.serve_forever, daemon=True).start()
pasta = tempfile.mkdtemp()
banco = os.path.join(pasta, "wpn.db")
db = sqlite3.connect(banco, isolation_level=None)
db.execute("pragma journal_mode=wal")
db.execute("create table NotificationHandler(RecordId integer primary key, PrimaryId text)")
db.execute('create table Notification("Order" integer primary key, Id integer, HandlerId integer, Type text, Payload blob, ArrivalTime integer)')
APPS = {"whatsapp": "5319275A.WhatsAppDesktop_x!App", "teams": "MSTeams_x!MSTeams", "outlook": "Microsoft.OutlookForWindows_x!App", "outro": "Outro.App!X"}
for i, a in enumerate(APPS): db.execute("insert into NotificationHandler values(?,?)", (i, APPS[a]))
hora = 133800000000000000


def avisar(app, *textos, xml=None, tipo="toast"):
    global hora
    hora += 1000
    xml = xml or '<toast><visual><binding template="ToastGeneric">' + "".join(f"<text>{t}</text>" for t in textos) + '<text placement="attribution">via X</text></binding></visual></toast>'
    db.execute("insert into Notification(Id,HandlerId,Type,Payload,ArrivalTime) values(1,?,?,?,?)", (list(APPS).index(app), tipo, xml.encode(), hora))


falhas = 0
def conferir(nome, esperado, espera=3.5):
    global falhas
    time.sleep(espera); veio = recebidos[:]; recebidos.clear()
    ok = veio == esperado; falhas += not ok
    print("OK    " if ok else "FALHOU", nome, "" if ok else f"esperado {esperado}, veio {veio}", flush=True)


with open(os.path.join(pasta, "ajustes.json"), "w") as f: json.dump({"Endereco": f"127.0.0.1:{srv.server_port}", "Fonte": "arquivo"}, f)
avisar("whatsapp", "Antigo", "não repetir")
env = dict(os.environ, RELOGIO_AVISOS_PASTA=pasta, RELOGIO_AVISOS_BANCO=banco)
cmd = [exe] if os.name == "nt" else ["mono", exe]

subprocess.run(cmd + ["--diagnostico"], env=env, timeout=40)
txt = open(os.path.join(pasta, "diagnostico.txt"), encoding="utf-8-sig").read()
print(txt)
if "conectado, firmware teste" not in txt: falhas += 1; print("FALHOU diagnóstico")

p = subprocess.Popen(cmd, env=env)
conferir("não repete avisos antigos", [], 7)
avisar("whatsapp", "Ana", "Chego às 8 &amp; já volto 😀"); conferir("WhatsApp com acento e emoji", [("whatsapp", "Ana", "Chego às 8 & já volto 😀")])
avisar("whatsapp", "Ana", "Chego às 8 &amp; já volto 😀"); conferir("repetido em 10 s é ignorado", [])
avisar("teams", "Bruno", "Viu?", "agora"); conferir("Teams junta os textos", [("teams", "Bruno", "Viu? agora")])
avisar("outlook", "Loja", "Pedido"); avisar("outro", "Coisa", "x"); conferir("Outlook e desconhecidos vêm desligados", [])
avisar("whatsapp", xml="<toast quebrado"); avisar("whatsapp", "x", tipo="badge"); avisar("whatsapp", "T" * 100, "m" * 300)
conferir("aviso ruim é pulado e texto longo é cortado", [("whatsapp", "T" * 80, "m" * 160)])
if "Outro.App!X" not in json.load(open(os.path.join(pasta, "ajustes.json"), encoding="utf-8"))["Vistos"]: falhas += 1; print("FALHOU lista de outros apps")
if p.poll() is not None: falhas += 1; print("FALHOU o programa fechou sozinho")
p.terminate()
print("tudo certo" if not falhas else f"{falhas} falha(s)")
os._exit(1 if falhas else 0)
