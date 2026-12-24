#!/usr/bin/env bash
# Compila e roda todos os testes de PC do firmware (sem placa).
# Uso: bash tests/host/run_all.sh
set -euo pipefail
cd "$(dirname "$0")"
OUT="${TMPDIR:-/tmp}/glados-host-tests"
mkdir -p "$OUT"
FLAGS="-std=c++17 -O1 -I. -I../../firmware/src"

g++ $FLAGS eye_host_test.cpp -o "$OUT/eye" && "$OUT/eye" > /dev/null && echo "olho ok"
g++ $FLAGS features_test.cpp -o "$OUT/features" && "$OUT/features"
g++ $FLAGS icons_compile_test.cpp -o "$OUT/icons" && "$OUT/icons" | head -1
g++ $FLAGS nlu_test.cpp ../../firmware/src/nlu.cpp -o "$OUT/nlu" && "$OUT/nlu" | tail -1
# ponte_test usa o HMAC do OpenSSL (pacote libssl-dev no Ubuntu/Debian)
g++ $FLAGS ponte_test.cpp -lcrypto -o "$OUT/ponte" && "$OUT/ponte"
g++ $FLAGS gesto_test.cpp -o "$OUT/gesto" && "$OUT/gesto"

# Testes das frentes: cada t_<nome>.sh compila e roda o seu (recebe OUT e FLAGS).
export OUT FLAGS
for t in t_*.sh; do
  [ -e "$t" ] || continue
  bash "$t"
done
