#!/usr/bin/env python3
"""Relógio Construtor: repassa para o relógio os avisos do Teams e do WhatsApp que chegam no Mac.

Lê a central de notificações do macOS (só leitura) e manda cada aviso novo dos apps escolhidos
para http://<relogio>/api/notify pela rede local. Nada sai da sua casa.

Uso:
  python3 relogio-avisos.py                 # fica rodando
  python3 relogio-avisos.py --teste         # manda um aviso de teste para o relógio e sai
  python3 relogio-avisos.py --sem-texto     # mostra só quem mandou, sem o texto da mensagem
  python3 relogio-avisos.py --relogio 192.168.0.50

Precisa de Acesso Total ao Disco para o app Terminal (Ajustes do Sistema > Privacidade e Segurança).
"""
import argparse, glob, json, os, plistlib, sqlite3, sys, time, urllib.request

RELOGIO = "relogio.local"   # ou o IP que aparece em Ajustes no relógio

# app do Mac -> tipo de aviso no relógio (cor, ícone e som)
APPS = {
    "com.microsoft.teams2": "teams",
    "com.microsoft.teams": "teams",
    "net.whatsapp.whatsapp": "whatsapp",
    "desktop.whatsapp": "whatsapp",
    "whatsapp": "whatsapp",
    # Tire o # para repassar também:
    # "com.microsoft.outlook": "email",
    # "com.apple.mail": "email",
    # "com.tinyspeck.slackmacgap": "chat",
}

def achar_banco():
    home = os.path.expanduser("~")
    opcoes = [os.path.join(home, "Library/Group Containers/group.com.apple.usernoted/db2/db")]
    try:
        d = os.popen("getconf DARWIN_USER_DIR").read().strip()
        if d: opcoes.append(os.path.join(d, "com.apple.notificationcenter/db2/db"))
    except Exception:
        pass
    opcoes += glob.glob("/private/var/folders/*/*/0/com.apple.notificationcenter/db2/db")
    for p in opcoes:
        if os.path.exists(p):
            return p
    return opcoes[0]

def abrir(path):
    return sqlite3.connect(f"file:{path}?mode=ro", uri=True, timeout=2)

def sem_permissao(e):
    print("\n!! O macOS não deixou ler a central de notificações.")
    print("   Abra Ajustes do Sistema > Privacidade e Segurança > Acesso Total ao Disco,")
    print("   ligue o Terminal (ou adicione com o +), feche e abra o Terminal de novo.")
    print(f"   (detalhe: {e})\n")
    sys.exit(2)

def enviar(relogio, src, title, msg, de=""):
    body = json.dumps({"src": src, "title": title[:80], "msg": msg[:160], "from": de[:40], "prio": 3}).encode()
    req = urllib.request.Request(f"http://{relogio}/api/notify", data=body, headers={"Content-Type": "application/json"})
    try:
        urllib.request.urlopen(req, timeout=4).read()
        return True
    except Exception as e:
        print(f"   não consegui falar com o relógio em {relogio}: {e}")
        return False

def ler(row_data):
    try:
        d = plistlib.loads(row_data)
    except Exception:
        return None
    if not isinstance(d, dict):
        return None
    req = d.get("req") or {}
    return {
        "app": str(d.get("app") or "").lower(),
        "titl": str(req.get("titl") or ""),
        "subt": str(req.get("subt") or ""),
        "body": str(req.get("body") or ""),
    }

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--relogio", default=RELOGIO)
    ap.add_argument("--teste", action="store_true")
    ap.add_argument("--sem-texto", action="store_true")
    ap.add_argument("--todos", action="store_true", help="mostra no Terminal o nome de todos os apps que avisam (para descobrir um app novo)")
    a = ap.parse_args()

    if a.teste:
        ok = enviar(a.relogio, "teams", "Teste do Mac", "Se apareceu no relógio, está tudo certo", "relogio-avisos")
        print("aviso de teste enviado" if ok else "não deu para enviar")
        return

    path = achar_banco()
    print(f"lendo {path}")
    try:
        db = abrir(path)
        ultimo = db.execute("SELECT IFNULL(MAX(rec_id), 0) FROM record").fetchone()[0]
        db.close()
    except Exception as e:
        sem_permissao(e)
    print(f"pronto: repassando {', '.join(sorted(set(APPS.values())))} para {a.relogio} (Ctrl+C para parar)")
    vistos = {}
    while True:
        try:
            db = abrir(path)
            rows = db.execute("SELECT rec_id, data FROM record WHERE rec_id > ? ORDER BY rec_id", (ultimo,)).fetchall()
            db.close()
        except sqlite3.OperationalError as e:
            if "authoriz" in str(e) or "unable to open" in str(e):
                sem_permissao(e)
            time.sleep(3); continue
        for rec_id, data in rows:
            ultimo = max(ultimo, rec_id)
            n = ler(data)
            if not n: continue
            if a.todos: print(f"   [{n['app']}] {n['titl']}")
            src = APPS.get(n["app"])
            if not src: continue
            chave = (n["app"], n["titl"], n["body"])
            if time.time() - vistos.get(chave, 0) < 10: continue
            vistos[chave] = time.time()
            title = n["titl"] or ("Teams" if src == "teams" else "WhatsApp")
            msg = "" if a.sem_texto else n["body"]
            de = n["subt"] if n["subt"] and n["subt"] != title else ""
            print(time.strftime("%H:%M:%S"), src, "-", title)
            enviar(a.relogio, src, title, msg, de)
        if len(vistos) > 200: vistos = {k: v for k, v in vistos.items() if time.time() - v < 60}
        time.sleep(1.5)

if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\nparado")
