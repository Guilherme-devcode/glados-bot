#!/usr/bin/env bash
# Voz: buffer circular, VAD com WAVs sintéticos, quadros e vetor, sessões, toque e fila de fala.
# Para ver o VAD numa gravação sua (16 kHz, mono, 16 bits): voz_test vetores/voz.json saida.wav gravacao.wav
set -euo pipefail
cd "$(dirname "$0")"
OUT="${OUT:-${TMPDIR:-/tmp}}"
g++ ${FLAGS:--std=c++17 -O1 -I. -I../../firmware/src} -Wall -Wextra -Wno-deprecated-declarations -pthread \
  voz_test.cpp -lcrypto -o "$OUT/voz"
"$OUT/voz" vetores/voz.json "$OUT/voz_vad.wav"
