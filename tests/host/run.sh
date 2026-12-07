#!/usr/bin/env bash
# Compila o motor do olho (firmware/src/eye.cpp) no PC com um display falso
# e imprime os quadros (1 linha de 8192 '0'/'1' por quadro) em stdout.
# Uso: bash tests/host/run.sh > quadros.txt
set -euo pipefail
cd "$(dirname "$0")"
g++ -std=c++17 -O1 -I. -I../../firmware/src eye_host_test.cpp -o /tmp/eye_host_test
/tmp/eye_host_test
