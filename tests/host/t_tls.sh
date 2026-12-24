#!/usr/bin/env bash
# Precisa do openssl e do mbedtls 2.28 (pacote libmbedtls-dev no Ubuntu/Debian).
set -euo pipefail
cd "$(dirname "$0")"
OUT="${OUT:-$(mktemp -d)}"
FLAGS="${FLAGS:--std=c++17 -O1 -I. -I../../firmware/src}"
if ! echo '#include <mbedtls/x509_crt.h>' | g++ -E -x c++ - > /dev/null 2>&1; then
  echo "FALHOU: tls_test nao rodou, instale libmbedtls-dev" >&2
  exit 1
fi
P="$OUT/certs"; rm -rf "$P"; mkdir -p "$P"
ch() { openssl ecparam -name prime256v1 -genkey -noout -out "$P/$1.key" 2>/dev/null; }
# cert <saída> <chave> <CN> <CN e arquivo do emissor> <chave do emissor> <CA:TRUE|CA:FALSE>
cert() {
  openssl req -new -key "$P/$2.key" -subj "/O=Teste/CN=$3" -out "$P/r.csr" 2>/dev/null
  printf 'basicConstraints=critical,%s\nsubjectAltName=DNS:robo.teste\n' "$6" > "$P/ext"
  if [ "$1" = "$4" ]; then
    openssl x509 -req -in "$P/r.csr" -signkey "$P/$5.key" -days 365 -extfile "$P/ext" -out "$P/$1.pem" 2>/dev/null
  else
    openssl x509 -req -in "$P/r.csr" -CA "$P/$4.pem" -CAkey "$P/$5.key" -set_serial "$RANDOM" -days 365 -extfile "$P/ext" -out "$P/$1.pem" 2>/dev/null
  fi
  openssl x509 -in "$P/$1.pem" -outform DER -out "$P/$1.der"
}
for k in raiz antiga estranha impostora inter folha outra; do ch "$k"; done
cert raiz raiz "Raiz" raiz raiz CA:TRUE
cert antiga antiga "Raiz Antiga" antiga antiga CA:TRUE
cert raiz_cruzada raiz "Raiz" antiga antiga CA:TRUE
cert inter inter "Inter" raiz raiz CA:TRUE
cert folha folha "robo.teste" inter inter CA:FALSE
cert estranha estranha "Estranha" estranha estranha CA:TRUE
cert folha_estranha outra "robo.teste" estranha estranha CA:FALSE
cert impostora impostora "Raiz" impostora impostora CA:TRUE
cert folha_impostora outra "robo.teste" impostora impostora CA:FALSE
cert falsa outra "Inter" falsa outra CA:TRUE
cert folha_forjada outra "robo.teste" falsa outra CA:FALSE
cert folha_de_folha outra "robo.teste" folha folha CA:FALSE
python3 - "$P" <<'P2'
import sys
sys.path.insert(0, "../../tools")
import gen_cert_bundle as g
open(sys.argv[1] + "/bundle", "wb").write(g.gerar(open(sys.argv[1] + "/raiz.pem").read()))
P2
g++ $FLAGS tls_test.cpp -lmbedx509 -lmbedcrypto -o "$OUT/tls" && "$OUT/tls" "$P" "$P/bundle" ../../data/cert/x509_crt_bundle
