#!/usr/bin/env python3
"""Gera personality_data.h (firmware) e atualiza a prévia a partir de
data/personality.json — a fonte única das frases.

    python3 tools/gen_personality.py          # gera/atualiza
    python3 tools/gen_personality.py --check  # só confere (usado nos testes)
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
JSON_PATH = ROOT / "data" / "personality.json"
HEADER_PATH = ROOT / "firmware" / "src" / "personality_data.h"
PREVIEW_PATH = ROOT / "simulator" / "faces_preview.html"

EMOCOES = ["neutra", "feliz", "brava", "entediada", "curiosa",
           "sonolenta", "surpresa", "carinhosa"]
MARK_BEGIN = "/*PERSONALITY_JSON_BEGIN*/"
MARK_END = "/*PERSONALITY_JSON_END*/"


def load() -> dict:
    data = json.loads(JSON_PATH.read_text(encoding="utf-8"))
    return {k: v for k, v in data.items() if not k.startswith("_")}


def c_str(s: str) -> str:
    s = s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n")
    return '"' + s + '"'


def render_header(data: dict) -> str:
    banks = {k: v for k, v in data.items() if isinstance(v, list)}
    out = [
        "#pragma once",
        "// personality_data.h — GERADO por tools/gen_personality.py a partir de",
        "// data/personality.json. NÃO edite à mão: edite o JSON e rode o gerador.",
        "",
    ]
    for key, lines in banks.items():
        name = "G_" + key.upper()
        out.append(f"static const char* const {name}[] = {{")
        out += [f"    {c_str(line)}," for line in lines]
        out.append("};")
        out.append(f"static const int {name}_N = {len(lines)};")
        out.append("")
    out.append("static const char G_PROMPT_SISTEMA[] = " + c_str(data["prompt_sistema"]) + ";")
    out.append("")
    out.append("struct GladosHumor { const char* nome; const char* texto; };")
    out.append("static const GladosHumor G_HUMOR[] = {")
    for k, v in data["orientacao_humor"].items():
        out.append(f"    {{{c_str(k)}, {c_str(v)}}},")
    out.append("};")
    out.append(f"static const int G_HUMOR_N = {len(data['orientacao_humor'])};")
    out.append("")
    out.append("struct GladosBanco { const char* nome; const char* const* linhas; int n; };")
    out.append("static const GladosBanco G_EMOCOES[] = {")
    for e in EMOCOES:
        out.append(f'    {{"{e}", G_EMOCAO_{e.upper()}, G_EMOCAO_{e.upper()}_N}},')
    out.append("};")
    out.append(f"static const int G_EMOCOES_N = {len(EMOCOES)};")
    out.append("")
    return "\n".join(out)


def render_preview(text: str, banks: dict) -> str:
    blob = json.dumps(banks, ensure_ascii=False, indent=1)
    pat = re.compile(re.escape(MARK_BEGIN) + r".*?" + re.escape(MARK_END), re.S)
    if not pat.search(text):
        return text
    return pat.sub(lambda _m: f"{MARK_BEGIN} {blob} {MARK_END}", text)


def main() -> int:
    check = "--check" in sys.argv
    banks = load()
    header = render_header(banks)
    ok = True

    if check:
        if not HEADER_PATH.exists() or HEADER_PATH.read_text(encoding="utf-8") != header:
            print("personality_data.h desatualizado: rode tools/gen_personality.py")
            ok = False
        if PREVIEW_PATH.exists():
            cur = PREVIEW_PATH.read_text(encoding="utf-8")
            if render_preview(cur, banks) != cur:
                print("faces_preview.html desatualizado: rode tools/gen_personality.py")
                ok = False
        return 0 if ok else 1

    HEADER_PATH.write_text(header, encoding="utf-8")
    n = sum(len(v) for v in banks.values() if isinstance(v, list))
    print(f"escrito {HEADER_PATH.relative_to(ROOT)} ({n} frases)")
    if PREVIEW_PATH.exists():
        cur = PREVIEW_PATH.read_text(encoding="utf-8")
        PREVIEW_PATH.write_text(render_preview(cur, banks), encoding="utf-8")
        print(f"atualizado {PREVIEW_PATH.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
