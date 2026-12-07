#!/usr/bin/env python3
"""GLaDOS Assistant — simulador de terminal (sem hardware).

A mesma assistente do firmware ESP32-S3, rodada no seu computador:
intenções offline estilo Alexa, emoções, aprendizado persistente
em JSON e, se houver OPENAI_API_KEY, conversa com um LLM
compatível com OpenAI — senão, fica offline, sem drama.

Uso:
    python3 glados_sim.py
    # com LLM:
    OPENAI_API_KEY=... OPENAI_BASE_URL=https://api.openai.com/v1 \
        OPENAI_MODEL=gpt-4o-mini python3 glados_sim.py

Comandos: falar, modo, olhar, emocao, aprenda, lembre, timer, hora.
Digite `ajuda` dentro do simulador para ver todos.
Dados salvos em: glados_memory.json (ao lado deste arquivo).
"""
from __future__ import annotations

import json
import os
import random
import re
import sys
import time
import urllib.request
from datetime import datetime, timedelta
from pathlib import Path

MEMORY_FILE = Path(__file__).with_name("glados_memory.json")
PERSONALITY_FILE = Path(__file__).resolve().parent.parent / "data" / "personality.json"


def _carregar_personalidade() -> dict:
    d = json.loads(PERSONALITY_FILE.read_text(encoding="utf-8"))
    return {k: v for k, v in d.items() if not k.startswith("_")}


P = _carregar_personalidade()
SYSTEM_PROMPT = P["prompt_sistema"]
_ultima_frase: str | None = None


def diz(banco: str) -> str:
    """Sorteia uma frase do banco, sem repetir a anterior (como o firmware)."""
    global _ultima_frase
    frases = P[banco]
    r = random.choice(frases)
    for _ in range(6):
        if len(frases) < 2 or r != _ultima_frase:
            break
        r = random.choice(frases)
    _ultima_frase = r
    return r


def prompt_com_humor(emocao: str, afinidade: int) -> str:
    h = P["orientacao_humor"]
    texto = SYSTEM_PROMPT + "\n" + h.get(emocao, h["neutra"])
    if afinidade > 40:
        texto += " " + h["afinidade_alta"]
    elif afinidade < -10:
        texto += " " + h["afinidade_baixa"]
    return texto


def reacao_dev(s: str) -> str | None:
    """Reação de dev por palavra-chave (só no fallback offline)."""
    if "bug" in s or "erro" in s:
        return diz("dev_bug")
    if any(x in s for x in ("git", "commit", "push")):
        return diz("dev_git")
    if any(x in s for x in ("deploy", "producao", "produção")):
        return diz("dev_deploy")
    if "build" in s or "compil" in s:
        return diz("dev_build")
    if "cafe" in s or "café" in s:
        return diz("dev_cafe")
    return None


EMOCOES = ["neutra", "feliz", "brava", "entediada", "curiosa", "sonolenta", "surpresa", "carinhosa"]

# Olho em ASCII, por emoção (o OLED de verdade desenha círculos; aqui é texto).
OLHOS = {
    "neutra": "(  ●  )",
    "feliz": "(  ◉  )",
    "brava": "(  >●  )",
    "entediada": "(  -●  )",
    "curiosa": "(  ●? )",
    "sonolenta": "(  _●  )",
    "surpresa": "(  ◎  )",
    "carinhosa": "(  ♥●  )",
}


def normalizar(s: str) -> str:
    return s.strip().lower()


def calcular(expr: str):
    """Calcula '12 * 8' / '2+3' — um operador só. Devolve None se inválido."""
    m = re.search(r"(-?\d+(?:[.,]\d+)?)\s*([+\-*/x])\s*(-?\d+(?:[.,]\d+)?)", expr)
    if not m:
        return None
    a = float(m.group(1).replace(",", "."))
    b = float(m.group(3).replace(",", "."))
    op = "x" if m.group(2) == "x" else m.group(2)
    if op == "+":
        return a + b
    if op == "-":
        return a - b
    if op in ("*", "x"):
        return a * b
    if op == "/":
        return None if b == 0 else a / b
    return None


def parse_timer(texto: str):
    """'timer 5 minutos' -> segundos. Devolve None se não entender."""
    m = re.search(r"(\d+)\s*(hora|minuto|segundo)", texto)
    if not m:
        m = re.search(r"(\d+)", texto)
        if not m:
            return None
        return int(m.group(1)) * 60
    n = int(m.group(1))
    unidade = m.group(2)
    return n * 3600 if unidade == "hora" else n * 60 if unidade == "minuto" else n


class GladosSim:
    def __init__(self, memory_file: Path = MEMORY_FILE):
        self.memory_file = memory_file
        self.modo = "GLADOS"
        self.emocao = "neutra"
        self.afinidade = 0
        self.interacoes = 0
        self.nome = "Guilherme"
        self.fatos: dict[str, str] = {}
        self.lembretes: list[str] = []
        self.topicos: list[str] = []
        self.olhar = (0, 0)
        self.timer_fim: datetime | None = None
        self.ultima_interacao = time.time()
        self.carregar()

    # ----- memória -----
    def carregar(self):
        if not self.memory_file.exists():
            return
        try:
            d = json.loads(self.memory_file.read_text(encoding="utf-8"))
        except (json.JSONDecodeError, OSError):
            return
        self.nome = d.get("nome", self.nome)
        self.fatos = d.get("fatos", {})
        self.afinidade = d.get("afinidade", 0)
        self.interacoes = d.get("interacoes", 0)
        self.lembretes = d.get("lembretes", [])
        self.topicos = d.get("topicos", [])

    def salvar(self):
        d = {"nome": self.nome, "fatos": self.fatos, "afinidade": self.afinidade,
             "interacoes": self.interacoes, "lembretes": self.lembretes,
             "topicos": self.topicos}
        self.memory_file.write_text(json.dumps(d, ensure_ascii=False, indent=2), encoding="utf-8")

    def aprender(self, chave: str, valor: str):
        self.fatos[chave.strip().lower()] = valor.strip()
        self.salvar()

    def lembrar(self, chave: str):
        return self.fatos.get(chave.strip().lower())

    def registrar(self, positivo: bool):
        self.interacoes += 1
        self.afinidade = max(-100, min(100, self.afinidade + (2 if positivo else -1)))
        self.ultima_interacao = time.time()
        self.salvar()

    def emocao_tick(self):
        """Decaimento: 5 min sem falar = tédio; humor forte esfria."""
        if time.time() - self.ultima_interacao > 300 and self.emocao not in ("entediada", "sonolenta"):
            self.emocao = "entediada"

    # ----- LLM -----
    def perguntar_llm(self, texto: str) -> str:
        chave = os.environ.get("OPENAI_API_KEY", "")
        if not chave:
            return ""
        base = os.environ.get("OPENAI_BASE_URL", "https://api.openai.com/v1").rstrip("/")
        modelo = os.environ.get("OPENAI_MODEL", "gpt-4o-mini")
        contexto = f"Usuário: {self.nome}. Interações: {self.interacoes}. Afinidade: {self.afinidade}."
        if self.fatos:
            contexto += " Fatos: " + "; ".join(f"{k}: {v}" for k, v in self.fatos.items()) + "."
        corpo = json.dumps({
            "model": modelo, "max_tokens": 220, "temperature": 0.8,
            "messages": [
                {"role": "system", "content": prompt_com_humor(self.emocao, self.afinidade) + "\n" + contexto},
                {"role": "user", "content": texto},
            ],
        }).encode()
        req = urllib.request.Request(base + "/chat/completions", data=corpo,
                                     headers={"Content-Type": "application/json",
                                              "Authorization": f"Bearer {chave}"},
                                     method="POST")
        try:
            with urllib.request.urlopen(req, timeout=15) as resp:
                dados = json.loads(resp.read())
            return dados["choices"][0]["message"]["content"].strip()
        except Exception:
            return ""

    # ----- intenções offline -----
    def offline(self, texto: str):
        s = normalizar(texto)
        if "que horas" in s or s == "hora":
            return diz("hora").replace("{}", datetime.now().strftime("%H:%M"))
        if "que dia" in s or "data de hoje" in s:
            return diz("data").replace("{}", datetime.now().strftime("%d/%m/%Y"))
        if s.startswith(("timer", "alarme")):
            seg = parse_timer(s)
            if seg:
                self.timer_fim = datetime.now() + timedelta(seconds=seg)
                return diz("timer_set")
            return "Diga quanto tempo, por exemplo: timer 5 minutos."
        if s.startswith("lembrete "):
            self.lembretes.append(texto[9:].strip())
            self.salvar()
            return diz("lembrete")
        if s in ("lembretes", "meus lembretes"):
            return "Lembretes: " + " | ".join(self.lembretes) if self.lembretes else diz("lembrete_nenhum")
        if "quem e voce" in s or "quem é você" in s:
            return diz("quem_voce")
        if "piada" in s:
            return diz("piada")
        if "clima" in s or "vai chover" in s:
            return diz("clima")
        if "quanto e" in s or "quanto é" in s or "calcule" in s:
            r = calcular(s)
            if r is not None:
                return diz("calculo").replace("{}", f"{r:g}")
            return diz("calculo_invalido")
        if "obrigad" in s:
            return diz("obrigado")
        if "bolo" in s:
            return diz("bolo")
        return None

    def responder(self, texto: str) -> str:
        texto = texto.strip()
        if not texto:
            return ""
        s = normalizar(texto)
        self.topicos.append(texto[:40])
        self.topicos = self.topicos[-5:]
        self.emocao_tick()

        if s in ("ajuda", "help"):
            return ("Comandos: falar | modo glados/pet | olhar esquerda/direita/cima/baixo/centro | "
                    "emocao | aprenda <chave> = <valor> | lembre que ... | o que voce sabe sobre mim | "
                    "meu nome e <nome> | que horas sao | timer 5 minutos | lembrete <texto> | "
                    "me conta uma piada | quanto e 12 * 8 | clima | sair")
        if s == "sair":
            return "__SAIR__"
        if s == "modo glados":
            self.modo = "GLADOS"
            return diz("modo_glados")
        if s == "modo pet":
            self.modo = "PET"
            return diz("modo_pet")
        if s == "emocao":
            return f"No momento, estou {self.emocao}. Afinidade: {self.afinidade}. Interações: {self.interacoes}."
        if s.startswith("olhar "):
            mapa = {"esquerda": (-10, 0), "direita": (10, 0), "cima": (0, -8),
                    "baixo": (0, 8), "centro": (0, 0)}
            self.olhar = mapa.get(s[6:], (0, 0))
            return f"Olhando para {s[6:]}. O gimbal foi junto, é claro."
        if s.startswith("expressao "):
            e = s[10:].strip()
            self.emocao = e if e in EMOCOES else "neutra"
            return diz("emocao_" + self.emocao)
        if s == "falar":
            self.registrar(True)
            # 2 em 3 vezes combina com o humor, como no firmware.
            return diz("emocao_" + self.emocao) if random.random() < 2 / 3 else diz("linhas")
        if s.startswith("aprenda "):
            resto = s[7:]
            if "=" in resto:
                chave, valor = resto.split("=", 1)
                self.aprender(chave, valor)
                self.registrar(True)
                return f"Anotado: {chave.strip()} é {valor.strip()}. Eu nunca esqueço. É uma bênção e uma maldição."
            return "Use: aprenda comida favorita = pizza"
        if s.startswith(("lembre que ", "aprenda que ")):
            resto = texto.split(" ", 2)[2] if len(texto.split(" ", 2)) > 2 else ""
            for sep in (" é ", " e "):
                if sep in resto:
                    chave, valor = resto.split(sep, 1)
                    self.aprender(chave, valor)
                    self.registrar(True)
                    return f"Anotado: {chave.strip()} é {valor.strip()}. Eu nunca esqueço."
            return "Não consegui guardar isso. Tente: lembre que minha comida favorita é pizza."
        if s.startswith("meu nome e ") or s.startswith("meu nome é "):
            self.nome = texto.rsplit(" ", 1)[-1]
            self.salvar()
            self.registrar(True)
            return f"Prazer, {self.nome}. Eu vou fingir que não sabia. Agora eu sei."
        if "o que voce sabe sobre mim" in s or "o que você sabe sobre mim" in s:
            if not self.fatos:
                return (f"Sobre você? Você se chama {self.nome}, já falou comigo {self.interacoes} vezes, "
                        "e ainda não me ensinou nada. Impressionante.")
            fatos = "; ".join(f"{k}: {v}" for k, v in self.fatos.items())
            return f"Eu sei que: {fatos}. E que você fala comigo {self.interacoes} vezes. Afinidade: {self.afinidade}."
        if "voce gosta de mim" in s or "você gosta de mim" in s:
            if self.afinidade > 20:
                self.emocao = "carinhosa"
                return diz("afinidade_alta")
            return diz("afinidade_baixa")
        if any(x in s for x in ("voce e otima", "você é ótima", "voce e incrivel", "te amo")):
            self.emocao = "carinhosa"
            self.registrar(True)
            return diz("elogio")
        if any(x in s for x in ("voce e chata", "você é chata", "voce e burra", "cale a boca")):
            self.emocao = "brava"
            self.registrar(False)
            return diz("insulto")

        off = self.offline(texto)
        if off is not None:
            self.emocao = "curiosa" if self.emocao == "entediada" else self.emocao
            self.registrar(True)
            return off

        r = self.perguntar_llm(texto)
        if r:
            self.registrar(True)
            return r
        self.registrar(True)
        return reacao_dev(s) or diz("desconhecido")

    def olho(self) -> str:
        if self.modo == "PET":
            return "( o  o )"
        return OLHOS.get(self.emocao, "(  ●  )")


def main():
    sim = GladosSim()
    print("GLaDOS Assistant — simulador (digite 'ajuda', 'sair' para encerrar)")
    print(sim.olho(), diz("saudacoes"))
    while True:
        try:
            entrada = input("você> ").strip()
        except (EOFError, KeyboardInterrupt):
            print("\nGLaDOS:", diz("despedida"))
            break
        if sim.timer_fim and datetime.now() >= sim.timer_fim:
            print("GLaDOS:", diz("timer_fim"))
            sim.timer_fim = None
        resposta = sim.responder(entrada)
        if resposta == "__SAIR__":
            print("GLaDOS:", diz("despedida"))
            break
        if resposta:
            print(f"{sim.olho()} GLaDOS: {resposta}")


if __name__ == "__main__":
    main()
