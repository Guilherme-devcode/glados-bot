#!/usr/bin/env python3
"""Manda um aviso assinado para o robô (POST /notify). Só biblioteca padrão.

    python3 tools/notificar.py 192.168.0.50 --icone foguete --texto "deploy ok"
    python3 tools/notificar.py 192.168.0.50 --icone chat --texto "LEAD NOVO" --falar
    python3 tools/notificar.py 192.168.0.50 --icone agenda --reuniao 30

A chave é a mesma da ponte (npm run parear), lida de ~/.glados-ponte/chave,
de --chave-arquivo ou da variável GLADOS_CHAVE; nunca da linha de comando.
O relógio do PC precisa estar certo: a assinatura vale 30 s.
"""
import argparse
import hashlib
import hmac
import http.client
import json
import os
import re
import secrets
import sys
import time
from pathlib import Path


def assinar(chave, ts, nonce, corpo):
    texto = f"1\nnotify\n{ts}\n{nonce}\n".encode() + corpo  # ver ponte_proto.h
    return hmac.new(chave, texto, hashlib.sha256).hexdigest()


def montar(chave, aviso, ts=None, nonce=None):
    """(cabeçalhos, corpo) prontos para o POST."""
    corpo = json.dumps(aviso, ensure_ascii=False, separators=(",", ":")).encode()
    if len(corpo) > 512:
        raise ValueError("aviso grande demais (máximo de 512 bytes)")
    ts = int(time.time()) if ts is None else ts
    nonce = nonce or secrets.token_hex(12)
    return {
        "Content-Type": "application/json",
        "Content-Length": str(len(corpo)),
        "X-Glados-Ts": str(ts),
        "X-Glados-Nonce": nonce,
        "X-Glados-Hmac": assinar(chave, ts, nonce, corpo),
    }, corpo


def ler_chave(arquivo):
    hexa = os.environ.get("GLADOS_CHAVE") if arquivo is None else None
    if hexa is None:
        hexa = Path(arquivo or "~/.glados-ponte/chave").expanduser().read_text()
    hexa = hexa.strip()
    if not re.fullmatch(r"[0-9a-fA-F]{64}", hexa):
        raise ValueError("a chave precisa ter 64 dígitos hex")
    return bytes.fromhex(hexa)


def main():
    p = argparse.ArgumentParser(description="Manda um aviso assinado para o robô.")
    p.add_argument("robo", help="IP do robô (aparece no Serial quando o Wi-Fi conecta)")
    p.add_argument("--porta", type=int, default=80)
    p.add_argument("--icone", default="sino")
    p.add_argument("--texto", default="")
    p.add_argument("--falar", action="store_true", help="ela comenta o aviso")
    p.add_argument("--reuniao", type=int, metavar="MIN", help="liga o modo reunião por MIN minutos")
    p.add_argument("--chave-arquivo")
    p.add_argument("--mostrar", action="store_true", help="imprime a requisição em vez de enviar")
    a = p.parse_args()

    aviso = {"icon": a.icone}
    if a.texto:
        aviso["text"] = a.texto
    if a.falar:
        aviso["say"] = True
    if a.reuniao:
        aviso["meeting"] = a.reuniao
    try:
        cab, corpo = montar(ler_chave(a.chave_arquivo), aviso)
    except (OSError, ValueError) as e:
        print(f"Erro: {e}", file=sys.stderr)
        return 2

    if a.mostrar:
        linhas = ["POST /notify HTTP/1.1", f"Host: {a.robo}"] + [f"{k}: {v}" for k, v in cab.items()]
        sys.stdout.buffer.write("\r\n".join(linhas).encode() + b"\r\n\r\n" + corpo)
        return 0
    try:
        c = http.client.HTTPConnection(a.robo, a.porta, timeout=10)
        c.request("POST", "/notify", corpo, cab)
        r = c.getresponse()
        print(r.status, r.read().decode("utf-8", "replace").strip())
        return 0 if r.status == 200 else 1
    except OSError as e:
        print(f"Erro: não falei com o robô em {a.robo}:{a.porta}: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
