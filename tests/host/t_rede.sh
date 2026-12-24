#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
OUT="${OUT:-$(mktemp -d)}"
FLAGS="${FLAGS:--std=c++17 -O1 -I. -I../../firmware/src}"
g++ $FLAGS rede_test.cpp -o "$OUT/rede" && "$OUT/rede"
g++ $FLAGS http_test.cpp -o "$OUT/http" && "$OUT/http"
