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
    import re
    assert re.search(r"\d{2}:\d{2}", r)


def test_data():
    sim = _sim()
    import re
    assert re.search(r"\d{2}/\d{2}/\d{4}", sim.responder("que dia e hoje"))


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
    import json
    d = json.loads((Path(__file__).resolve().parent.parent / "data" / "personality.json").read_text(encoding="utf-8"))
    assert sim.responder("me conta uma piada") in d["piada"]
    assert sim.responder("quem e voce") in d["quem_voce"]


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


def test_rostos_novos_no_simulador():
    sim = _sim()
    for e in ("triste", "desconfiada", "apaixonada", "tonta", "assustada", "convencida",
              "festeira", "rindo", "maravilhada", "descolada", "chorosa", "envergonhada"):
        sim.responder("expressao " + e)
        assert sim.emocao == e and sim.olho() not in ("(  ●  )", "( o  o )"), e
    sim.responder("expressao sono")
    assert sim.emocao == "sonolenta"
    sim.responder("expressao banana")
    assert sim.emocao == "neutra"
    sim.afinidade = 51
    sim.responder("voce e otima")
    assert sim.emocao == "apaixonada"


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


# ---------- personalidade ----------
import json  # noqa: E402
import re  # noqa: E402
import subprocess  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent


def test_personalidade_em_sincronia():
    """personality_data.h e a prévia devem refletir data/personality.json."""
    r = subprocess.run([sys.executable, str(ROOT / "tools" / "gen_personality.py"), "--check"],
                       capture_output=True, text=True)
    assert r.returncode == 0, r.stdout


def test_bancos_de_emocao_completos():
    d = json.loads((ROOT / "data" / "personality.json").read_text(encoding="utf-8"))
    for e in ["neutra", "feliz", "brava", "entediada", "curiosa", "sonolenta", "surpresa", "carinhosa",
              "triste", "desconfiada", "apaixonada", "tonta", "assustada", "convencida",
              "festeira", "rindo", "maravilhada", "descolada", "chorosa", "envergonhada"]:
        assert len(d["emocao_" + e]) >= 5, e
    assert all(isinstance(x, str) and x for k, v in d.items() if isinstance(v, list) for x in v)


def test_sem_falas_do_roteiro():
    """As frases devem ser originais: nada de bordões conhecidos do jogo."""
    d = json.loads((ROOT / "data" / "personality.json").read_text(encoding="utf-8"))
    todo = " ".join(x for v in d.values() if isinstance(v, list) for x in v).lower()
    for proibido in ["bolo é uma mentira", "neurotoxina", "pela ciência", "aperture"]:
        assert proibido not in todo


def test_templates_com_valor():
    sim = _sim()
    assert "{}" not in sim.responder("que horas sao")
    assert "{}" not in sim.responder("quanto e 12 * 8")


def test_reacao_dev_e_desconhecido():
    sim = _sim()
    r = sim.responder("meu deploy quebrou")
    assert r in json.loads((ROOT / "data" / "personality.json").read_text(encoding="utf-8"))["dev_deploy"]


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


def test_motor_do_olho_compila_e_anima():
    """Compila eye.cpp no PC (display falso) e confere que o olho anima sem travar."""
    import shutil
    if not shutil.which("g++"):
        return
    r = subprocess.run(["bash", str(ROOT / "tests" / "host" / "run.sh")], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    quadros = [q for q in r.stdout.split("\n") if q]
    assert len(quadros) == 248 and all(len(q) == 128 * 64 for q in quadros)
    # o olho muda de rosto e o último quadro (modo normal, depois do pet) tem pixels acesos
    assert len(set(quadros)) > 100
    assert "1" in quadros[-1]


# ---------- ícones no lugar do olho ----------
def test_icons_em_sincronia():
    r = subprocess.run([sys.executable, str(ROOT / "tools" / "gen_icons.py"), "--check"],
                       capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr


def test_icons_dialeto_valido_e_variado():
    txt = (ROOT / "data" / "icons.txt").read_text(encoding="utf-8")
    nomes = re.findall(r"^@icon\s+(\w+)", txt, re.M)
    assert len(nomes) == len(set(nomes)) >= 30
    for obrigatorio in ("agenda", "trofeu", "pr", "sino", "relogio", "timer"):
        assert obrigatorio in nomes


def test_icons_host_compila_e_preenche_pixels():
    exe = "/tmp/icons_host_test"
    src = ROOT / "tests" / "host" / "icons_compile_test.cpp"
    r = subprocess.run(["g++", "-std=c++17", "-O1", "-I", str(ROOT / "tests" / "host"),
                        "-I", str(ROOT / "firmware" / "src"), str(src), "-o", exe],
                       capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    out = subprocess.run([exe], capture_output=True, text=True).stdout
    assert "icones ok" in out
    assert "PULL REQUEST #42 APROVADO!" in out


def test_icons_eye_host_gera_quadros():
    exe = "/tmp/eye_host_icons"
    r = subprocess.run(["g++", "-std=c++17", "-O1", "-I", str(ROOT / "tests" / "host"),
                        "-I", str(ROOT / "firmware" / "src"),
                        str(ROOT / "tests" / "host" / "eye_host_test.cpp"), "-o", exe],
                       capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    frames = subprocess.run([exe, "icons"], capture_output=True, text=True).stdout.split()
    assert len(frames) == 330
    assert any(f.count("1") > 300 for f in frames)           # algo desenhado
    assert len(set(frames)) > 150                             # e animando


def test_features_logica_pura_no_pc():
    exe = "/tmp/features_host_test"
    r = subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-I", str(ROOT / "firmware" / "src"),
                        str(ROOT / "tests" / "host" / "features_test.cpp"), "-o", exe],
                       capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    out = subprocess.run([exe], capture_output=True, text=True)
    assert out.returncode == 0 and "features ok" in out.stdout, out.stdout


def test_bancos_das_features_existem():
    import json as _j
    d = _j.loads((ROOT / "data" / "personality.json").read_text(encoding="utf-8"))
    for b in ("pomo_inicio", "pomo_pausa", "pomo_longa", "reuniao_inicio", "tapinha", "acordou_susto", "madrugada",
              "jogo_ganhou", "jogo_perdeu", "ci_ok", "ci_falha", "pr_novo", "lead", "clima_fmt", "jogo_dado"):
        assert len(d[b]) >= 1, b
    for b in ("pomo_inicio", "pomo_pausa", "pomo_longa", "reuniao_inicio", "clima_fmt", "jogo_dado"):
        assert all("{}" in f for f in d[b]), b


def test_nlu_entende_frases_em_portugues():
    """Compila o NLU no PC e roda a tabela de frases (tests/host/nlu_test.cpp)."""
    exe = "/tmp/nlu_host_test"
    r = subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-O1",
                        "-I", str(ROOT / "firmware" / "src"),
                        str(ROOT / "tests" / "host" / "nlu_test.cpp"),
                        str(ROOT / "firmware" / "src" / "nlu.cpp"), "-o", exe],
                       capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    out = subprocess.run([exe], capture_output=True, text=True)
    assert out.returncode == 0, out.stdout[-2000:]
    assert " 0 falhas" in out.stdout
