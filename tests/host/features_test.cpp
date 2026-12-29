#include "features_logic.h"
#include <cstdio>
#include <cstring>
#define CHECK(c) do { if (!(c)) { printf("FALHOU: %s (linha %d)\n", #c, __LINE__); return 1; } } while (0)
int main() {
  feat::Pomodoro p;
  CHECK(p.start(0, 25, 5) == feat::Pomodoro::INICIO_FOCO);
  CHECK(p.tick(25 * 60000UL - 1) == feat::Pomodoro::NENHUM);
  CHECK(p.restanteSeg(60000UL) == 24 * 60);
  unsigned long t = 25 * 60000UL;
  CHECK(p.tick(t) == feat::Pomodoro::INICIO_PAUSA);
  t += 5 * 60000UL; CHECK(p.tick(t) == feat::Pomodoro::INICIO_FOCO);
  for (int i = 0; i < 2; i++) { t += 25 * 60000UL; CHECK(p.tick(t) == feat::Pomodoro::INICIO_PAUSA); t += 5 * 60000UL; CHECK(p.tick(t) == feat::Pomodoro::INICIO_FOCO); }
  t += 25 * 60000UL; CHECK(p.tick(t) == feat::Pomodoro::INICIO_PAUSA_LONGA);
  CHECK(p.focosFeitos == 4);
  p.stop(); CHECK(!p.ativo()); CHECK(p.tick(t + 10000000UL) == feat::Pomodoro::NENHUM);

  // Anel de foco: 1 no começo, metade na metade, 0 no fim; nas pausas também.
  {
    feat::Pomodoro q;
    CHECK(q.fracaoRestante(0) == -1.0f);
    auto perto = [](float a, float b) { return a - b < 0.001f && b - a < 0.001f; };
    unsigned long ini = 5000;
    q.start(ini, 25, 5);
    for (int fase = 0; fase < 8; fase++) {  // foco/pausa x3, foco, pausa longa
      const unsigned long dur = (fase % 2 == 0 ? 25 : fase == 7 ? 15 : 5) * 60000UL;
      CHECK(perto(q.fracaoRestante(ini), 1.0f)); CHECK(perto(q.fracaoRestante(ini + dur / 2), 0.5f));
      CHECK(q.fracaoRestante(ini + dur) == 0.0f);
      ini += dur; q.tick(ini);
    }
    q.stop(); CHECK(q.fracaoRestante(ini) == -1.0f);
  }
  CHECK(feat::brilhoAlvo(100, false, false) == 100); CHECK(feat::brilhoAlvo(100, true, false) == 10);
  CHECK(feat::brilhoAlvo(100, false, true) == 40); CHECK(feat::brilhoAlvo(100, true, true) == 10);
  CHECK(feat::brilhoAlvo(5, true, true) == 5); CHECK(feat::brilhoAlvo(30, false, true) == 30);

  feat::Reuniao r; r.start(1000, 30);
  CHECK(!r.tick(1000 + 30 * 60000UL - 1)); CHECK(r.tick(1000 + 30 * 60000UL)); CHECK(!r.ativa);

  CHECK(feat::ppt(0, 2) == 1); CHECK(feat::ppt(2, 0) == -1); CHECK(feat::ppt(1, 1) == 0);
  CHECK(feat::ppt(1, 0) == 1); CHECK(feat::ppt(2, 1) == 1); CHECK(feat::ppt(0, 1) == -1);
  CHECK(feat::parImpar(0, 3, 3) == 1); CHECK(feat::parImpar(1, 3, 3) == -1); CHECK(feat::parImpar(1, 2, 3) == 1);

  CHECK(feat::classificarToque(10) == feat::TOQUE_NENHUM); CHECK(feat::classificarToque(200) == feat::TOQUE_TAPINHA);
  CHECK(feat::classificarToque(1000) == feat::TOQUE_NENHUM); CHECK(feat::classificarToque(2500) == feat::TOQUE_LONGO);
  CHECK(feat::ehMadrugada(0) && feat::ehMadrugada(4) && !feat::ehMadrugada(5) && !feat::ehMadrugada(23));
  CHECK(!strcmp(feat::iconeClima(0), "sol")); CHECK(!strcmp(feat::iconeClima(61), "chuva")); CHECK(!strcmp(feat::iconeClima(95), "raio"));
  puts("features ok"); return 0;
}
