// Seguir de perto: direção, mancha da mesa, perda, objeto parado e botões do app.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include "gimbal_logic.h"
#include "seguir_logic.h"
#define OK(c) do { if (!(c)) { printf("FALHOU linha %d: %s\n", __LINE__, #c); exit(1); } } while (0)
using seguir::Seguidor;
static uint32_t t = 1000;
static void por(Seguidor& s, int x, int y, int n, int ms) { for (int f = 0; f < ms; f += 60) { t += 60; s.quadro(x, y, n, t, 0); } }

// O laço inteiro: o sensor gira com a cabeça e o servo chega atrasado. O vulto está parado no quarto.
struct Volta { float fim, balanco, passou; bool seguiu; };
static Volta laco(float alvo, int amp, int atrasoMs, bool som, float inicio = 0, float campo = 28.0f) {
  Seguidor s; pescoco::Pescoco p; p.amplitude(amp); p.postura(2, -1); p.falando(som, 0.0f, 0.5f);
  static float hist[64]; for (float& h : hist) h = inicio;
  p.mirar(inicio, 0); for (int i = 0; i < 300; i++) p.tick(0.02f);
  const int volta = atrasoMs / 20;
  float mn = 1e9f, mx = -1e9f, passou = 0;
  for (int i = 0; i < 400; i++) {  // 8 s
    t += 20; hist[i % 64] = -p.pan();
    const float real = hist[(i + 64 - volta) % 64], visto = alvo - real;
    if (i % 3 == 0) s.quadro(std::fabs(visto) <= campo ? 1856 - (int)(visto / campo * 1856) : 0, 1856, std::fabs(visto) <= campo ? 200 : 0, t, -p.pan());
    if (s.seguindo()) p.mirar(s.graus(), s.y());
    p.tick(0.02f);
    const float a = -p.pan(), alem = alvo > inicio ? a - alvo : alvo - a;
    if (alem > passou) passou = alem;
    if (i > 250) { mn = a < mn ? a : mn; mx = a > mx ? a : mx; }
  }
  return {-p.pan(), mx - mn, passou, s.seguindo()};
}

int main() {
  for (int amp = 0; amp < 3; amp++) for (int atraso : {0, 60, 120, 180}) for (int som = 0; som < 2; som++) for (float alvo : {25.0f, -25.0f, 10.0f}) for (float campo : {22.0f, 30.0f}) {
    if (std::fabs(alvo) > campo) continue;
    const Volta v = laco(alvo, amp, atraso, som, 0, campo);
    if (!(v.seguiu && std::fabs(v.fim - alvo) < 2.0f && v.balanco < 1.0f && v.passou < 8.0f)) { printf("FALHOU laco amp=%d atraso=%d som=%d alvo=%.0f campo=%.0f: fim=%.1f balanco=%.1f passou=%.1f\n", amp, atraso, som, alvo, campo, v.fim, v.balanco, v.passou); return 1; }
  }
  { const Volta v = laco(50, 1, 100, false, 30); OK(v.seguiu && std::fabs(v.fim - 50) < 2); }  // continua além do que via de frente
  { Seguidor s; por(s, 2650, 3712, 30, 60000); OK(!s.seguindo()); }  // a mancha medida na mesa
  { Seguidor s; por(s, 1856, 1856, 200, 120); OK(!s.seguindo()); por(s, 0, 0, 0, 300); OK(!s.seguindo()); }  // reflexo
  { Seguidor s; por(s, 0, 1856, 200, 1500); OK(s.seguindo()); OK(s.x() > 9 && std::fabs(s.y()) < 0.1f);  // 0 = direita
    por(s, 3712, 0, 200, 1500); OK(s.x() < -9 && s.y() < -7);                                             // esquerda, em cima
    por(s, 1856, 3712, 200, 1500); OK(std::fabs(s.x()) < 0.5f && s.y() > 7);                              // embaixo
    por(s, 0, 0, 0, 900); OK(s.seguindo());                                                                // segura um instante
    por(s, 0, 0, 0, 600); OK(!s.seguindo()); }
  { Seguidor s; por(s, 1000, 1856, 200, 600); const float a = s.x();  // não dá salto
    t += 60; s.quadro(3000, 1856, 200, t, 0); OK(a - s.x() > 0.5f && a - s.x() < 6); }
  { Seguidor s; por(s, 1000, 1000, 200, 15000); OK(s.seguindo()); por(s, 1100, 1050, 200, 10000); OK(!s.seguindo());  // enjoou da caneca
    por(s, 1000, 1000, 200, 60000); OK(!s.seguindo());
    por(s, 2000, 1000, 200, 600); OK(s.seguindo());   // mexeu: volta
    for (int i = 0; i < 40; i++) por(s, i % 2 ? 1000 : 2400, 1500, 200, 1000);
    OK(s.seguindo()); }                                // mexendo sempre, não enjoa
  { Seguidor s; por(s, 1000, 1000, 40, 1000); OK(!s.seguindo()); por(s, 1000, 1000, 60, 600); OK(s.seguindo());
    por(s, 1000, 1000, 40, 5000); OK(s.seguindo()); }  // na beirada do tamanho não fica piscando
  { Seguidor s; s.inverter(true, true); por(s, 0, 0, 200, 1500); OK(s.x() < -9 && s.y() > 7);
    s.ligar(false); OK(!s.seguindo()); por(s, 0, 0, 200, 1500); OK(!s.seguindo()); s.ligar(true); por(s, 0, 0, 200, 600); OK(s.seguindo()); }
  { Seguidor s; t = 0xFFFFFF00u; por(s, 0, 0, 200, 3000); OK(s.seguindo()); por(s, 0, 0, 0, 1500); OK(!s.seguindo()); }  // millis() deu a volta
  puts("seguir ok");
}
