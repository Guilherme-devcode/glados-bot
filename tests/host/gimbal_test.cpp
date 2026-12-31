// gimbal_test.cpp — o pescoço: limites, suavidade, gestos, fala, silêncio e susto.
#include "gimbal_logic.h"
#include <cstdio>
static int falhas = 0;
#define OK(c) do { if (!(c)) { printf("FALHOU linha %d: %s\n", __LINE__, #c); falhas++; } } while (0)
using namespace pescoco;

int main() {
  for (int amp = 0; amp < 3; amp++) for (int g = 0; g < kGestos; g++) for (int canto = 0; canto < 4; canto++) {
    Pescoco p; p.amplitude(amp);
    p.olhar(canto & 1 ? 10 : -10, canto & 2 ? 8 : -8); p.postura(canto & 1 ? 6 : -6, canto & 2 ? 5 : -5);
    for (int i = 0; i < 100; i++) p.tick(0.02f);
    p.gesto((GimbalGesture)g);
    float a = p.pan(), b = p.tilt(), maior = 0; int n = 0;
    while (p.gesticulando() && n < 500) {
      p.tick(0.02f); n++;
      const float d = fabsf(p.pan() - a) + fabsf(p.tilt() - b);
      if (d > maior) maior = d;
      a = p.pan(); b = p.tilt();
      OK(fabsf(a) <= PAN_MAX && fabsf(b) <= TILT_MAX);
    }
    OK(n > 10 && n < 300);            // termina, em até 6 s
    OK(maior <= VEL_SOMA * 0.02f + 0.1f);  // os dois juntos nunca passam do teto
  }
  { // amplo vai mais longe que o normal, e o normal mais que o suave
    float alc[3];
    for (int amp = 0; amp < 3; amp++) { Pescoco p; p.amplitude(amp); p.olhar(10, 0); for (int i = 0; i < 150; i++) p.tick(0.02f); alc[amp] = -p.pan(); }
    printf("alcance: %.0f %.0f %.0f graus\n", alc[0], alc[1], alc[2]);
    OK(alc[0] > 15 && alc[1] > alc[0] + 5 && alc[2] > alc[1] + 10);
  }
  { // todo gesto mexe de verdade e volta ao lugar
    for (int g = 0; g < kGestos; g++) {
      Pescoco p; p.amplitude(1); p.gesto((GimbalGesture)g); float m = 0;
      while (p.gesticulando()) { p.tick(0.02f); const float d = fabsf(p.pan()) + fabsf(p.tilt()); if (d > m) m = d; }
      for (int i = 0; i < 150; i++) p.tick(0.02f);
      OK(m > 2.0f); OK(fabsf(p.pan()) < 0.5f && fabsf(p.tilt()) < 0.5f);
    }
  }
  { // quieta: para em pouco tempo, mesmo no meio de um gesto
    Pescoco p; p.gesto(GimbalGesture::DANCAR); for (int i = 0; i < 20; i++) p.tick(0.02f);
    p.quieta(true); for (int i = 0; i < 25; i++) p.tick(0.02f);
    const float a = p.pan(); for (int i = 0; i < 20; i++) p.tick(0.02f);
    OK(fabsf(p.pan() - a) < 0.3f); OK(!p.andando());
  }
  { // dancando: só nos passos de dança; é o que deixa a escuta da sala não segurar a cabeça
    Pescoco p; OK(!p.dancando());
    p.gesto(GimbalGesture::ROCK); OK(p.dancando());
    while (p.gesticulando()) p.tick(0.02f);
    OK(!p.dancando());
    p.gesto(GimbalGesture::CONCORDAR); OK(p.gesticulando() && !p.dancando());
  }
  { // com som tocando, o gesto sai menor e mais devagar: juntos no máximo, a placa reinicia
    float ang[2] = {0, 0}, vel[2] = {0, 0};
    for (int som = 0; som < 2; som++) {
      Pescoco p; for (int i = 0; i < 40; i++) { p.falando(som, 0, 0); p.tick(0.02f); }
      p.gesto(GimbalGesture::ESPREGUICAR); float a = 0, b = 0;
      while (p.gesticulando()) {
        p.falando(som, 0, 0); p.tick(0.02f);
        ang[som] = fmaxf(ang[som], fabsf(p.pan()) + fabsf(p.tilt())); vel[som] = fmaxf(vel[som], (fabsf(p.pan() - a) + fabsf(p.tilt() - b)) / 0.02f);
        a = p.pan(); b = p.tilt();
      }
    }
    printf("gesto calada %.0f graus a %.0f/s, com som %.0f a %.0f/s\n", ang[0], vel[0], ang[1], vel[1]);
    OK(ang[1] > 8 && ang[1] < ang[0] * 0.65f && vel[1] < vel[0] * 0.65f);
  }
  { // dança: no amplo ela vai mais longe, mas os dois servos juntos ficam no teto menor
    for (int g = (int)GimbalGesture::BALANCO; g < kGestos; g++) {
      float m[2] = {0, 0};
      for (int amp = 1; amp < 3; amp++) {
        Pescoco p; p.amplitude(amp); p.gesto((GimbalGesture)g); float a = 0, b = 0;
        while (p.gesticulando()) {
          p.tick(0.02f);
          m[amp - 1] = fmaxf(m[amp - 1], fabsf(p.pan()) + fabsf(p.tilt()));
          OK(fabsf(p.pan() - a) + fabsf(p.tilt() - b) <= VEL_SOMA * DANCA_VEL * 0.02f + 0.1f);
          a = p.pan(); b = p.tilt();
        }
      }
      OK(m[0] > 12 && m[1] > m[0] * 1.2f);
    }
  }
  { // fala: balança; calou, volta
    Pescoco p; float m = 0;
    for (int i = 0; i < 200; i++) { p.falando(true, 0.6f, (i * 37 % 100) / 100.0f); p.tick(0.02f); if (fabsf(p.pan()) > m) m = fabsf(p.pan()); }
    OK(m > 2 && m < 16);
    for (int i = 0; i < 100; i++) { p.falando(false, 0, 0); p.tick(0.02f); }
    OK(fabsf(p.pan()) < 0.5f);
  }
  { // susto: batida sim, fala e ventilador não, e só um por minuto
    Estrondo e; for (int i = 0; i < 50; i++) OK(!e.quadro(430, 430, i * 20));
    OK(e.quadro(9000, 430, 2000)); OK(!e.quadro(430, 430, 2020)); OK(!e.quadro(430, 430, 2040)); OK(!e.quadro(9000, 430, 2060));
    for (int i = 0; i < 3; i++) e.quadro(430, 430, 63000 + i * 20);
    OK(e.quadro(9000, 430, 64000));
    Estrondo f; float r = 430; for (int i = 0; i < 60; i++) { r = r < 9000 ? r * 1.8f : 9000; OK(!f.quadro(r, 430, i * 20)); }
    Estrondo h; for (int i = 0; i < 50; i++) OK(!h.quadro(i % 5 ? 700 : 2400, 430, i * 20));
  }
  puts(falhas ? "gimbal: FALHOU" : "gimbal ok");
  return falhas != 0;
}
