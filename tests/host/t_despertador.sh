#!/usr/bin/env bash
# Despertador: a vez do app, relógio sem acerto e o canto.
set -euo pipefail
cd "$(dirname "$0")"
OUT="${OUT:-$(mktemp -d)}"; FLAGS="${FLAGS:--std=c++17 -O1 -I. -I../../firmware/src}"
g++ $FLAGS despertador_test.cpp -o "$OUT/despertador"
"$OUT/despertador"
