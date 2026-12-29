#!/usr/bin/env bash
# Rostos novos, modo pet expressivo, soneca e anel de foco.
set -euo pipefail
cd "$(dirname "$0")"
OUT="${OUT:-$(mktemp -d)}"; FLAGS="${FLAGS:--std=c++17 -O1 -I. -I../../firmware/src}"
g++ $FLAGS rostos_test.cpp -o "$OUT/rostos"
"$OUT/rostos"
