#!/usr/bin/env bash
# Estados do olho (ouvindo, pensando, falando), transições e humor.
set -euo pipefail
cd "$(dirname "$0")"
OUT="${OUT:-$(mktemp -d)}"; FLAGS="${FLAGS:--std=c++17 -O1 -I. -I../../firmware/src}"
g++ $FLAGS atividade_test.cpp -o "$OUT/atividade"
"$OUT/atividade"
