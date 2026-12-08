#!/usr/bin/env python3
"""Gera, a partir de data/icons.txt, o C++ dos ícones (firmware/src/icons_data.h)
e o JS equivalente dentro da prévia (simulator/faces_preview.html).

    python3 tools/gen_icons.py          # gera/atualiza
    python3 tools/gen_icons.py --check  # só confere (usado nos testes)
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "data" / "icons.txt"
HEADER = ROOT / "firmware" / "src" / "icons_data.h"
FONT_H = ROOT / "firmware" / "src" / "icons_font.h"
PREVIEW = ROOT / "simulator" / "faces_preview.html"
MARK_B, MARK_E = "/*ICONS_JS_BEGIN*/", "/*ICONS_JS_END*/"

# Fonte 3x5 (A-Z, 0-9 e alguns símbolos). Cada glifo: 5 linhas de 3 colunas.
G = {
    " ": ["...", "...", "...", "...", "..."],
    "!": [".#.", ".#.", ".#.", "...", ".#."],
    "#": ["#.#", "###", "#.#", "###", "#.#"],
    "$": [".##", "##.", ".#.", ".##", "##."],
    "%": ["#.#", "..#", ".#.", "#..", "#.#"],
    "'": [".#.", ".#.", "...", "...", "..."],
    "(": [".#.", "#..", "#..", "#..", ".#."],
    ")": [".#.", "..#", "..#", "..#", ".#."],
    "*": ["#.#", ".#.", "###", ".#.", "#.#"],
    "+": ["...", ".#.", "###", ".#.", "..."],
    ",": ["...", "...", "...", ".#.", "#.."],
    "-": ["...", "...", "###", "...", "..."],
    ".": ["...", "...", "...", "...", ".#."],
    "/": ["..#", "..#", ".#.", "#..", "#.."],
    "0": ["###", "#.#", "#.#", "#.#", "###"],
    "1": [".#.", "##.", ".#.", ".#.", "###"],
    "2": ["###", "..#", "###", "#..", "###"],
    "3": ["###", "..#", "###", "..#", "###"],
    "4": ["#.#", "#.#", "###", "..#", "..#"],
    "5": ["###", "#..", "###", "..#", "###"],
    "6": ["###", "#..", "###", "#.#", "###"],
    "7": ["###", "..#", ".#.", ".#.", ".#."],
    "8": ["###", "#.#", "###", "#.#", "###"],
    "9": ["###", "#.#", "###", "..#", "###"],
    ":": ["...", ".#.", "...", ".#.", "..."],
    ";": ["...", ".#.", "...", ".#.", "#.."],
    "=": ["...", "###", "...", "###", "..."],
    "?": ["###", "..#", ".##", "...", ".#."],
    "@": ["###", "#.#", "###", "#..", "###"],
    "A": [".#.", "#.#", "###", "#.#", "#.#"],
    "B": ["##.", "#.#", "##.", "#.#", "##."],
    "C": [".##", "#..", "#..", "#..", ".##"],
    "D": ["##.", "#.#", "#.#", "#.#", "##."],
    "E": ["###", "#..", "##.", "#..", "###"],
    "F": ["###", "#..", "##.", "#..", "#.."],
    "G": [".##", "#..", "#.#", "#.#", ".##"],
    "H": ["#.#", "#.#", "###", "#.#", "#.#"],
    "I": ["###", ".#.", ".#.", ".#.", "###"],
    "J": ["..#", "..#", "..#", "#.#", ".#."],
    "K": ["#.#", "#.#", "##.", "#.#", "#.#"],
    "L": ["#..", "#..", "#..", "#..", "###"],
    "M": ["#.#", "###", "###", "#.#", "#.#"],
    "N": ["##.", "#.#", "#.#", "#.#", "#.#"],
    "O": [".#.", "#.#", "#.#", "#.#", ".#."],
    "P": ["##.", "#.#", "##.", "#..", "#.."],
    "Q": [".#.", "#.#", "#.#", "##.", ".##"],
    "R": ["##.", "#.#", "##.", "#.#", "#.#"],
    "S": [".##", "#..", ".#.", "..#", "##."],
    "T": ["###", ".#.", ".#.", ".#.", ".#."],
    "U": ["#.#", "#.#", "#.#", "#.#", "###"],
    "V": ["#.#", "#.#", "#.#", "#.#", ".#."],
    "W": ["#.#", "#.#", "###", "###", "#.#"],
    "X": ["#.#", "#.#", ".#.", "#.#", "#.#"],
    "Y": ["#.#", "#.#", ".#.", ".#.", ".#."],
    "Z": ["###", "..#", ".#.", "#..", "###"],
}
BLANK = ["...", "...", "...", "...", "..."]


def parse() -> list[dict]:
    icons, cur = [], None
    for raw in SRC.read_text(encoding="utf-8").split("\n"):
        if cur is None:
            if raw.startswith("@icon"):
                nome, apelidos, ms = [x.strip() for x in raw[5:].split("|")]
                cur = {"nome": nome, "apelidos": apelidos, "ms": int(ms), "body": []}
            continue
        if raw.startswith("@end"):
            icons.append(cur)
            cur = None
        elif not raw.lstrip().startswith("#"):
            cur["body"].append(raw)
    if cur is not None:
        raise SystemExit("bloco @icon sem @end: " + cur["nome"])
    return icons


def validate(icons):
    names = set()
    for ic in icons:
        body = "\n".join(ic["body"])
        if ic["nome"] in names:
            raise SystemExit("ícone repetido: " + ic["nome"])
        names.add(ic["nome"])
        bad = re.findall(r"\d+\.\d+(?!\d|f)", body)
        if bad:
            raise SystemExit(f"{ic['nome']}: literal sem sufixo f (o ESP32 não tem double rápido): {bad[:3]}")
        for tok in ("(int)", "double", "auto ", "String", "malloc"):
            if tok in body:
                raise SystemExit(f"{ic['nome']}: não use {tok!r} no dialeto")
        if not re.fullmatch(r"[a-z0-9_]+", ic["nome"]):
            raise SystemExit("nome inválido: " + ic["nome"])


def cpp(icons) -> str:
    out = ["#pragma once",
           "// icons_data.h — GERADO por tools/gen_icons.py a partir de data/icons.txt.",
           "// NÃO edite à mão. Incluído só por icons.cpp, depois de icons.h.", ""]
    for ic in icons:
        out.append(f"static void ic_{ic['nome']}(float t) {{")
        out += ["  " + l for l in ic["body"] if l.strip()]
        out += ["}", ""]
    out.append("struct IconDef { const char* nome; const char* apelidos; unsigned short ms; void (*draw)(float); };")
    out.append("static const IconDef G_ICONS[] = {")
    for ic in icons:
        out.append(f'    {{"{ic["nome"]}", "{ic["apelidos"]}", {ic["ms"]}, ic_{ic["nome"]}}},')
    out += ["};", f"static const int G_ICONS_N = {len(icons)};", ""]
    return "\n".join(out)


def font_h() -> str:
    out = ["#pragma once",
           "// icons_font.h — GERADO por tools/gen_icons.py. Fonte 3x5, ASCII 32..90.",
           "#include <stdint.h>", "",
           "static const uint8_t G_FONT[59][5] = {"]
    for code in range(32, 91):
        rows = G.get(chr(code), BLANK)
        vals = ", ".join("0b" + "".join("1" if c == "#" else "0" for c in r) for r in rows)
        out.append(f"    {{{vals}}},  // '{chr(code)}'")
    out += ["};", ""]
    return "\n".join(out)


def to_js(body: str) -> str:
    body = re.sub(r"(\d)f\b", r"\1", body)
    body = re.sub(r"\b(float|int)\s+", "let ", body)
    return body


def js(icons) -> str:
    rows = []
    for code in range(32, 91):
        g = G.get(chr(code), BLANK)
        rows.append("[" + ",".join(str(int("".join("1" if c == "#" else "0" for c in r), 2)) for r in g) + "]")
    out = ["const FONT = [" + ",".join(rows) + "];"]
    for ic in icons:
        out.append(f"function ic_{ic['nome']}(t) {{")
        out += ["  " + to_js(l) for l in ic["body"] if l.strip()]
        out.append("}")
    out.append("const ICONS = [")
    for ic in icons:
        out.append(f'  {{ nome: "{ic["nome"]}", apelidos: "{ic["apelidos"]}", ms: {ic["ms"]}, fn: ic_{ic["nome"]} }},')
    out.append("];")
    return "\n".join(out)


def inject(text: str, blob: str) -> str:
    pat = re.compile(re.escape(MARK_B) + r".*?" + re.escape(MARK_E), re.S)
    if not pat.search(text):
        return text
    return pat.sub(lambda _m: f"{MARK_B}\n{blob}\n{MARK_E}", text)


def main() -> int:
    check = "--check" in sys.argv
    icons = parse()
    validate(icons)
    header = cpp(icons)
    fonth = font_h()
    ok = True
    if check:
        if not FONT_H.exists() or FONT_H.read_text(encoding="utf-8") != fonth:
            print("icons_font.h desatualizado: rode tools/gen_icons.py"); ok = False
        if not HEADER.exists() or HEADER.read_text(encoding="utf-8") != header:
            print("icons_data.h desatualizado: rode tools/gen_icons.py"); ok = False
        if PREVIEW.exists():
            cur = PREVIEW.read_text(encoding="utf-8")
            if inject(cur, js(icons)) != cur:
                print("faces_preview.html (ícones) desatualizado: rode tools/gen_icons.py"); ok = False
        return 0 if ok else 1
    HEADER.write_text(header, encoding="utf-8")
    FONT_H.write_text(fonth, encoding="utf-8")
    print(f"escrito {HEADER.relative_to(ROOT)} ({len(icons)} ícones)")
    if PREVIEW.exists():
        cur = PREVIEW.read_text(encoding="utf-8")
        PREVIEW.write_text(inject(cur, js(icons)), encoding="utf-8")
        print("atualizado", PREVIEW.relative_to(ROOT))
    return 0


if __name__ == "__main__":
    sys.exit(main())
