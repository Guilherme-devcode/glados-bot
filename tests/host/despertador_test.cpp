#include "despertador_logic.h"
#include <cstdio>
#include <cstdlib>
using namespace despertador;
static int falhas = 0;
#define OK(c) do { if (!(c)) { printf("FALHOU linha %d: %s\n", __LINE__, #c); falhas++; } } while (0)
int main() {
  const uint32_t T = 1800000000u;
  { Agenda a; a.h[0] = T; a.h[1] = T + 86400; a.n = 2;
    OK(!a.venceu(T - 1)); OK(!a.venceu(T)); OK(!a.venceu(T + ESPERA_S - 1));  // a vez é do app
    OK(a.venceu(T + ESPERA_S)); OK(!a.venceu(T + ESPERA_S + 1)); OK(a.n == 1); OK(a.venceu(T + 86400 + ESPERA_S)); OK(a.n == 0); OK(!a.venceu(T + 999999)); }
  { Agenda a; a.h[0] = T; a.n = 1; OK(!a.venceu(1000)); OK(a.n == 1); OK(!a.venceu(T + VELHO_S + 1)); OK(a.n == 0); }  // relógio sem acerto; velho demais
  { Galo g; int16_t b[320]; OK(g.acabou()); g.comecar(); int n = 0, pico = 0; double soma = 0;
    while (!g.acabou()) { g.gerar(b, 320); n++; for (int i = 0; i < 320; i++) { pico = abs(b[i]) > pico ? abs(b[i]) : pico; soma += (double)b[i] * b[i]; } }
    printf("galo: %.2f s, pico %d, rms %.0f\n", n * 0.02, pico, sqrt(soma / (n * 320.0)));
    OK(n > 80 && n < 120); OK(pico > 5000 && pico < 16000); OK(sqrt(soma / (n * 320.0)) < 5100); }
  puts(falhas ? "despertador: FALHOU" : "despertador ok");
  return falhas != 0;
}
