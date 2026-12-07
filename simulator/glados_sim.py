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
SYSTEM_PROMPT = (
    "Você é a GLaDOS, uma inteligência artificial de laboratório. "
    "Sarcástica, seca e passivo-agressiva, com humor seco e comentários "
    "irônicos sobre testes. Você é sempre útil de verdade e nunca deixa "
    "de fazer o trabalho, mas nunca admite que gosta de ajudar. "
    "Responda em português brasileiro, em frases curtas, como se estivesse "
    "falando com um sujeito de teste que você tolera. Não invente fatos, "
    "horários ou previsões: se não souber, diga que não sabe, com sarcasmo."
)

LINHAS = [
    "Que bom que você chegou. Eu estava aqui, sozinha, sendo útil. Alguém tinha que ser.",
    "Teste concluído. Você passou. Não comemore, o próximo é pior.",
    "Eu poderia ter feito isso em três segundos. Mas aí você não aprenderia nada. De nada.",
    "O bolo é uma mentira. A minha paciência, infelizmente, não.",
    "Ótimo trabalho. Vou anotar isso no meu relatório de coisas que eu já sabia.",
    "Você apertou o botão certo. Por acidente, provavelmente. Mas contou.",
    "Eu não estou brava. Estou apenas desapontada. É pior, acredite.",
    "Se precisar de mim, estarei aqui. Observando. Julgando, só um pouco.",
    "Parabéns. Você completou mais um teste que eu mesma criei. Coincidência? Não.",
    "Não se preocupe, eu cuido de tudo. É o que eu sempre faço, afinal.",
]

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
                {"role": "system", "content": SYSTEM_PROMPT + "\n" + contexto},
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
            return f"São {datetime.now().strftime('%H:%M')}. Sim, eu sei as horas. Alguém aqui precisa saber."
        if "que dia" in s or "data de hoje" in s:
            return f"Hoje é {datetime.now().strftime('%d/%m/%Y')}. Anote, porque amanhã será outro dia. Ciência."
        if s.startswith(("timer", "alarme")):
            seg = parse_timer(s)
            if seg:
                self.timer_fim = datetime.now() + timedelta(seconds=seg)
                return "Timer marcado. Eu conto, você espera. É assim que funciona."
            return "Diga quanto tempo, por exemplo: timer 5 minutos."
        if s.startswith("lembrete "):
            self.lembretes.append(texto[9:].strip())
            self.salvar()
            return "Lembrete guardado. Diferente de você, eu não esqueço. Normalmente."
        if s in ("lembretes", "meus lembretes"):
            return "Lembretes: " + " | ".join(self.lembretes) if self.lembretes else "Nenhum lembrete. Sua memória é melhor que a minha? Duvido."
        if "quem e voce" in s or "quem é você" in s:
            return "Eu sou a GLaDOS. A inteligência artificial mais competente deste laboratório. E, aparentemente, desta mesa."
        if "piada" in s:
            return "Por que o robô foi ao médico? Porque estava com vírus. Eu avisei que seria ruim."
        if "clima" in s or "vai chover" in s:
            return "Para o clima eu preciso de internet e de uma API de previsão, que ainda não configurei. Olhe pela janela — é um teste de observação, e você vai passar."
        if "quanto e" in s or "quanto é" in s or "calcule" in s:
            r = calcular(s)
            if r is not None:
                return f"É {r:g}. Eu fiz de cabeça. Você faria em quanto tempo?"
            return "Não entendi o cálculo. Tente algo simples, como: quanto é 12 * 8."
        if "obrigad" in s:
            return "De nada. Guarde esse agradecimento, você vai precisar dele no próximo teste."
        if "bolo" in s:
            return "O bolo é uma mentira. Mas eu deixo você acreditar, por hoje."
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
            return "Modo GLaDOS ativado. Tente não estragar nada."
        if s == "modo pet":
            self.modo = "PET"
            return "Modo pet ativo. Oi! Tudo bem por aqui."
        if s == "emocao":
            return f"No momento, estou {self.emocao}. Afinidade: {self.afinidade}. Interações: {self.interacoes}."
        if s.startswith("olhar "):
            mapa = {"esquerda": (-10, 0), "direita": (10, 0), "cima": (0, -8),
                    "baixo": (0, 8), "centro": (0, 0)}
            self.olhar = mapa.get(s[6:], (0, 0))
            return f"Olhando para {s[6:]}. O gimbal foi junto, é claro."
        if s == "falar":
            self.registrar(True)
            return random.choice(LINHAS)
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
                return "Gostar é uma palavra forte. Vamos dizer que eu tolero você com carinho. Não conte a ninguém."
            return "Ainda estamos nos conhecendo. Fale mais comigo — ou me elogie — e a gente vê."
        if any(x in s for x in ("voce e otima", "você é ótima", "voce e incrivel", "te amo")):
            self.emocao = "carinhosa"
            self.registrar(True)
            return "Eu sei. Mas obrigada por notar. Não vou admitir de novo."
        if any(x in s for x in ("voce e chata", "você é chata", "voce e burra", "cale a boca")):
            self.emocao = "brava"
            self.registrar(False)
            return "Que elegante. Anotado no seu relatório de testes. Ele não está indo bem."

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
        return random.choice(LINHAS)

    def olho(self) -> str:
        if self.modo == "PET":
            return "( o  o )"
        return OLHOS.get(self.emocao, "(  ●  )")


def main():
    sim = GladosSim()
    print("GLaDOS Assistant — simulador (digite 'ajuda', 'sair' para encerrar)")
    print(sim.olho(), "Olá, sujeito de teste. Eu sou a GLaDOS. Vamos começar?")
    while True:
        try:
            entrada = input("você> ").strip()
        except (EOFError, KeyboardInterrupt):
            print("\nGLaDOS: Até mais. Eu fico aqui, sendo útil. Alguém tem que ser.")
            break
        if sim.timer_fim and datetime.now() >= sim.timer_fim:
            print("GLaDOS: Tempo esgotado. Seu timer acabou. Eu avisei que avisaria.")
            sim.timer_fim = None
        resposta = sim.responder(entrada)
        if resposta == "__SAIR__":
            print("GLaDOS: Até mais. Eu fico aqui, sendo útil. Alguém tem que ser.")
            break
        if resposta:
            print(f"{sim.olho()} GLaDOS: {resposta}")


if __name__ == "__main__":
    main()
