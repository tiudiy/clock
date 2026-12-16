#!/bin/bash
# Relógio Construtor: grava o Wi-Fi da casa no relógio pelo cabo USB.
# Dê dois cliques. A senha é digitada aqui, vai direto para a placa e não fica salva no Mac.
PY="$HOME/.pio-venv/bin/python"; [ -x "$PY" ] || PY=python3
exec "$PY" - <<'PYEOF'
import glob, getpass, subprocess, time, sys
try:
    import serial
except ImportError:
    print("Falta o pyserial. Rode: pip3 install pyserial"); sys.exit(1)
ports = sorted(glob.glob("/dev/cu.usbmodem*") + glob.glob("/dev/cu.usbserial*") + glob.glob("/dev/cu.wchusbserial*"))
if not ports: print("Não achei o relógio no USB. Confira o cabo."); input("Enter para sair"); sys.exit(1)
port = ports[0]
print("Relógio encontrado em", port)
ssid = input("Nome da rede Wi-Fi (2,4 GHz): ").strip()
pwd = getpass.getpass("Senha (não aparece enquanto digita; vazio se for aberta): ")
s = serial.Serial(port, 115200, timeout=1); time.sleep(0.5)
s.write(("WIFI " + ssid + ("\t" + pwd if pwd else "") + "\n").encode()); s.flush()
t0 = time.time(); ok = False
while time.time() - t0 < 4:
    l = s.readline().decode(errors="ignore").strip()
    if "rede salva" in l: ok = True; print("Pronto! O relógio salvou a rede e está reiniciando."); break
s.close()
if not ok: print("Enviei, mas não vi a confirmação. Se o relógio reiniciar e mostrar a hora, deu certo.")
print("Depois de uns 20 segundos o painel abre em http://relogio.local")
input("Enter para fechar")
PYEOF
