#!/usr/bin/env bash
# checar_tamanho.sh <saida-do-pio-run> [limite%] — falha se a flash passar do limite.
# Também falha se não achar a linha "Flash:", para a checagem não sumir em silêncio.
set -euo pipefail
limite="${2:-90}"
linha=$(grep -aE '^Flash: ' "$1" | tail -1 || true)
uso=$(sed -nE 's/.* ([0-9]+)\.?[0-9]*% .*/\1/p' <<<"$linha")
decimos=$(sed -nE 's/.* ([0-9]+)\.([0-9])% .*/\1\2/p' <<<"$linha")
[ -n "$uso" ] || { echo "nao achei o uso de flash em $1"; exit 1; }
decimos="${decimos:-${uso}0}"
echo "$linha"
if [ "$((10#$decimos))" -gt "$((limite * 10))" ]; then
  echo "flash acima de ${limite}%"
  exit 1
fi
