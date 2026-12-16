#!/bin/zsh
# Abre o repassador de avisos do Relógio Construtor numa janela do Terminal.
cd "$(dirname "$0")"
exec python3 relogio-avisos.py
