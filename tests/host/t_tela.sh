#!/usr/bin/env bash
# Tela espelhada no app: compressão.
set -euo pipefail
cd "$(dirname "$0")"
OUT="${OUT:-$(mktemp -d)}"; FLAGS="${FLAGS:--std=c++17 -O1 -I. -I../../firmware/src}"
g++ $FLAGS tela_test.cpp -o "$OUT/tela"
"$OUT/tela"
