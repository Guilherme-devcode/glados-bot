#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
OUT="${OUT:-$(mktemp -d)}"
FLAGS="${FLAGS:--std=c++17 -O1 -I. -I../../firmware/src}"
g++ $FLAGS notify_test.cpp -lcrypto -o "$OUT/notify" && "$OUT/notify"

# O que o tools/notificar.py assina, o verificador do firmware aceita.
export GLADOS_CHAVE=000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f
r=$(python3 ../../tools/notificar.py robo --icone foguete --texto 'deploy ok, é' --falar --mostrar | "$OUT/notify" "$(date +%s)")
[ "$r" = 200 ] || { echo "FALHOU: notificar.py -> $r"; exit 1; }
r=$(python3 ../../tools/notificar.py robo --icone foguete --mostrar | "$OUT/notify" "$(($(date +%s) + 60))")
[ "$r" = 401 ] || { echo "FALHOU: notificar.py velho -> $r"; exit 1; }
echo "notificar.py ok: assinatura aceita pelo verificador do firmware"
