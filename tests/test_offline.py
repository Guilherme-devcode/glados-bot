"""Testes do simulador GLaDOS (offline, sem rede, sem hardware).

Roda com pytest ou direto:
    python3 -m pytest tests/ -v
    python3 tests/test_offline.py
"""
import os
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "simulator"))

from glados_sim import GladosSim, calcular, parse_timer  # noqa: E402


def _sim():
    tmp = Path(tempfile.mkdtemp()) / "mem.json"
    return GladosSim(tmp)


def test_hora():
    sim = _sim()
    r = sim.responder("que horas sao")
    assert "São" in r and ":" in r


def test_data():
    sim = _sim()
    assert "Hoje é" in sim.responder("que dia e hoje")


def test_calculo():
    assert calcular("12 * 8") == 96
    assert calcular("2+3") == 5
    assert calcular("10 / 2") == 5
    assert calcular("10 / 0") is None
    assert calcular("oi") is None
    sim = _sim()
    assert "96" in sim.responder("quanto e 12 * 8")


def test_timer_parse():
    assert parse_timer("timer 5 minutos") == 300
    assert parse_timer("timer 30 segundos") == 30
    assert parse_timer("timer 1 hora") == 3600
    assert parse_timer("timer") is None


def test_piada_e_quem_e_voce():
    sim = _sim()
    assert "robô" in sim.responder("me conta uma piada")
    assert "GLaDOS" in sim.responder("quem e voce")


def test_clima_nao_inventa():
    sim = _sim()
    r = sim.responder("qual o clima hoje")
    assert "internet" in r.lower()
    assert "°" not in r  # não inventa temperatura


def test_aprender_e_lembrar():
    sim = _sim()
    sim.responder("aprenda comida favorita = pizza")
    assert sim.lembrar("comida favorita") == "pizza"
    r = sim.responder("o que voce sabe sobre mim")
    assert "pizza" in r


def test_aprender_frase_lembre_que():
    sim = _sim()
    sim.responder("lembre que minha cor favorita é azul")
    assert sim.lembrar("minha cor favorita") == "azul"


def test_emocao_elogio_e_insulto():
    sim = _sim()
    sim.responder("voce e otima")
    assert sim.emocao == "carinhosa"
    sim.responder("voce e chata")
    assert sim.emocao == "brava"


def test_afinidade_sobe_e_desce():
    sim = _sim()
    antes = sim.afinidade
    sim.responder("voce e otima")
    assert sim.afinidade > antes
    sim.responder("voce e chata")
    assert sim.afinidade < antes + 2


def test_memoria_persiste():
    tmp = Path(tempfile.mkdtemp()) / "mem.json"
    sim = GladosSim(tmp)
    sim.responder("aprenda time favorito = flamengo")
    sim2 = GladosSim(tmp)
    assert sim2.lembrar("time favorito") == "flamengo"


def test_modo_pet_muda_olho():
    sim = _sim()
    sim.responder("modo pet")
    assert sim.olho() == "( o  o )"
    sim.responder("modo glados")
    assert sim.olho() != "( o  o )"


def test_offline_sem_llm():
    os.environ.pop("OPENAI_API_KEY", None)
    sim = _sim()
    r = sim.responder("falar")
    assert isinstance(r, str) and len(r) > 0


if __name__ == "__main__":
    testes = [v for k, v in sorted(globals().items())
              if k.startswith("test_") and callable(v)]
    falhas = 0
    for t in testes:
        try:
            t()
            print(f"OK {t.__name__}")
        except AssertionError as e:
            falhas += 1
            print(f"FALHOU {t.__name__}: {e}")
    print(f"{len(testes) - falhas}/{len(testes)} testes passaram")
    raise SystemExit(1 if falhas else 0)
