#!/usr/bin/env bash
# Jogos: regras, dificuldade, voz e tela. Com uma pasta como argumento, salva as telas em PGM.
set -euo pipefail
cd "$(dirname "$0")"
OUT="${OUT:-$(mktemp -d)}"; FLAGS="${FLAGS:--std=c++17 -O1 -I. -I../../firmware/src}"
g++ $FLAGS jogos_test.cpp -o "$OUT/jogos"
"$OUT/jogos" "$@"
