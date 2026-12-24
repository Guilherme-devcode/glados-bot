// Teste no PC da máquina de estados do Wi-Fi (firmware/src/rede_estado.h).
#include "rede_estado.h"
#include <cstdio>
#include <initializer_list>

static int falhas = 0;
#define CHECA(cond) do { if (!(cond)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #cond); falhas++; } } while (0)
using namespace rede;

int main() {
  Maquina m;
  CHECA(m.begin(0, false) == Acao::NADA);
  CHECA(m.tick(99999, true) == Acao::NADA && m.estado() == Estado::DESLIGADA);

  // Começa pouco antes da volta do millis(): tudo tem que valer do mesmo jeito.
  for (uint32_t t0 : {1000u, 0xFFFFFFF0u, 0xFFFFC000u}) {
    Maquina r;
    uint32_t t = t0;
    CHECA(r.begin(t, true) == Acao::CONECTAR);
    for (uint32_t espera : {1000u, 2000u, 4000u, 8000u, 16000u, 32000u, 60000u, 60000u}) {
      CHECA(r.tick(t + TENTATIVA_MS - 1, false) == Acao::NADA);
      t += TENTATIVA_MS;
      CHECA(r.tick(t, false) == Acao::DESISTIR);
      CHECA(r.estado() == Estado::ESPERANDO && r.esperaMs() == espera);
      CHECA(r.tick(t + espera - 1, false) == Acao::NADA);
      t += espera;
      CHECA(r.tick(t, false) == Acao::CONECTAR);
    }
    CHECA(r.tick(t + 500, true) == Acao::SUBIU && r.estado() == Estado::CONECTADA);
    CHECA(r.tick(t + 600, true) == Acao::NADA);
    // Caiu: a espera volta para 1 s, e SUBIU sai de novo (NTP de novo).
    t += 5000;
    CHECA(r.tick(t, false) == Acao::CAIU && r.esperaMs() == 1000);
    CHECA(r.tick(t + 999, false) == Acao::NADA);
    CHECA(r.tick(t + 1000, false) == Acao::CONECTAR);
    CHECA(r.tick(t + 1500, true) == Acao::SUBIU);
    // IP que chega atrasado, durante a espera, também vale.
    CHECA(r.tick(t + 2000, false) == Acao::CAIU);
    CHECA(r.tick(t + 2100, true) == Acao::SUBIU);
  }
  if (falhas) { std::printf("%d falha(s)\n", falhas); return 1; }
  std::printf("rede ok: espera 1 a 60 s, queda, volta e virada do millis()\n");
  return 0;
}
