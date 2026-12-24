#!/usr/bin/env python3
"""Gera data/cert/x509_crt_bundle: as raízes da Mozilla no formato que
WiFiClientSecure::setCACertBundle() (core Arduino 2.0.17) espera.

Uso:
    pip download --no-deps certifi==2026.10.18 -d /tmp/c   # MPL-2.0
    unzip -o /tmp/c/certifi-*.whl certifi/cacert.pem -d /tmp/c
    python3 tools/gen_cert_bundle.py /tmp/c/certifi/cacert.pem
    python3 tools/gen_cert_bundle.py --listar             # o que está no arquivo atual

Formato (o mesmo do gen_crt_bundle.py do ESP-IDF; este script foi escrito do
zero, só com a biblioteca padrão): u16 nº de raízes; depois, em ordem crescente
do nome, cada uma com u16 tamanho do nome, u16 tamanho da chave, nome (DER do
subject) e chave (DER do SubjectPublicKeyInfo). Tudo big-endian.
"""
import base64
import hashlib
import re
import struct
import sys
from pathlib import Path

SAIDA = Path(__file__).resolve().parent.parent / "data" / "cert" / "x509_crt_bundle"


def tlv(b, i):
    """(tag, início do valor, fim) do elemento DER em i."""
    tag, n, j = b[i], b[i + 1], i + 2
    if n & 0x80:
        k = n & 0x7F
        n = int.from_bytes(b[j:j + k], "big")
        j += k
    if j + n > len(b):
        raise ValueError("DER truncado")
    return tag, j, j + n


def nome_e_chave(der):
    _, i, _ = tlv(der, 0)      # Certificate
    _, i, _ = tlv(der, i)      # tbsCertificate
    if der[i] == 0xA0:         # version [0]
        i = tlv(der, i)[2]
    for _ in range(4):         # serial, algoritmo, issuer, validade
        i = tlv(der, i)[2]
    fim_nome = tlv(der, i)[2]
    fim_chave = tlv(der, fim_nome)[2]
    return der[i:fim_nome], der[fim_nome:fim_chave]


def ler_pem(texto):
    for corpo in re.findall(r"-----BEGIN CERTIFICATE-----(.+?)-----END CERTIFICATE-----", texto, re.S):
        yield base64.b64decode("".join(corpo.split()))


def gerar(texto_pem):
    raizes = {}
    for der in ler_pem(texto_pem):
        nome, chave = nome_e_chave(der)
        if raizes.setdefault(nome, chave) != chave:
            raise ValueError(f"duas raízes com o mesmo nome: {rotulo(nome)}")
    if not raizes:
        raise ValueError("nenhum certificado no arquivo")
    b = struct.pack(">H", len(raizes))
    for nome, chave in sorted(raizes.items()):
        b += struct.pack(">HH", len(nome), len(chave)) + nome + chave
    return b


def ler_bundle(b):
    """[(nome, chave)] na ordem do arquivo; falha se sobrar ou faltar byte."""
    (n,), i, r = struct.unpack_from(">H", b), 2, []
    for _ in range(n):
        a, c = struct.unpack_from(">HH", b, i)
        i += 4
        r.append((b[i:i + a], b[i + a:i + a + c]))
        i += a + c
    if i != len(b):
        raise ValueError("tamanho do bundle não confere")
    return r


def rotulo(nome):
    """CN (ou OU/O) legível do subject DER."""
    achados, (_, i, fim) = {}, tlv(nome, 0)
    while i < fim:
        _, s, prox = tlv(nome, i)          # SET
        _, a, _ = tlv(nome, s)             # SEQUENCE
        _, o1, o2 = tlv(nome, a)           # OID
        _, v1, v2 = tlv(nome, o2)
        achados[nome[o1:o2]] = nome[v1:v2].decode("utf-8", "replace")
        i = prox
    for oid in (b"\x55\x04\x03", b"\x55\x04\x0b", b"\x55\x04\x0a"):
        if oid in achados:
            return achados[oid]
    return nome.hex()


def main(args):
    if args == ["--listar"]:
        for nome, _ in ler_bundle(SAIDA.read_bytes()):
            print(rotulo(nome))
        return 0
    if len(args) != 1 or args[0].startswith("-"):
        print(__doc__)
        return 2
    pem = Path(args[0]).read_text(encoding="utf-8")
    b = gerar(pem)
    SAIDA.parent.mkdir(parents=True, exist_ok=True)
    SAIDA.write_bytes(b)
    print(f"{SAIDA}: {len(ler_bundle(b))} raízes, {len(b)} bytes, sha256 {hashlib.sha256(b).hexdigest()}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
