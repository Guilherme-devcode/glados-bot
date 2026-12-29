#!/usr/bin/env bash
# Seguir com a cabeça o que chega perto do sensor de gestos.
set -euo pipefail
cd "$(dirname "$0")"
OUT="${OUT:-$(mktemp -d)}"; FLAGS="${FLAGS:--std=c++17 -O1 -I. -I../../firmware/src}"
g++ $FLAGS seguir_test.cpp -o "$OUT/seguir"
"$OUT/seguir"
