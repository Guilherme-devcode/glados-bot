#!/usr/bin/env bash
# Pescoço: limites, suavidade, gestos e susto.
set -euo pipefail
cd "$(dirname "$0")"
OUT="${OUT:-$(mktemp -d)}"; FLAGS="${FLAGS:--std=c++17 -O1 -I. -I../../firmware/src}"
g++ $FLAGS gimbal_test.cpp -o "$OUT/gimbal"
"$OUT/gimbal"
