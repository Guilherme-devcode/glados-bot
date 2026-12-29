#pragma once
// despertador_logic.h — sem Arduino, testado no PC (tests/host/despertador_test.cpp).
//
// Quem marca e toca é o app. O robô guarda os próximos horários e só canta sozinho se o app
// não apareceu: PC desligado, suspenso ou fora da rede.
#include <math.h>
#include <stddef.h>
#include <stdint.h>

namespace despertador {

constexpr int MAX = 7;
constexpr uint32_t ESPERA_S = 15;     // o app toca na hora e tira o horário da lista
constexpr uint32_t VELHO_S = 600;     // a placa ligou muito depois: não acorda ninguém à toa
constexpr uint32_t CICLO_MS = 9000, TOTAL_MS = 180000;

struct Agenda {
  uint32_t h[MAX] = {0};
  int n = 0;
  void tirar() { for (int i = 1; i < n; i++) h[i - 1] = h[i]; if (n) n--; }
  /** true uma vez por horário vencido. `agora` = segundos desde 1970; relógio sem acerto não vale. */
  bool venceu(uint32_t agora) {
    if (agora < 1700000000u) return false;
    while (n && agora > h[0] + VELHO_S) tirar();
    if (!n || agora < h[0] + ESPERA_S) return false;
    tirar();
    return true;
  }
};

/** Cocoricó feito na placa, em blocos de 16 kHz. */
class Galo {
 public:
  void comecar() { s_ = 0; i_ = 0; fase_ = 0; }
  bool acabou() const { return s_ >= N; }
  void gerar(int16_t* pcm, size_t n) {
    for (size_t k = 0; k < n; k++) {
      if (acabou()) { pcm[k] = 0; continue; }
      const Silaba& x = lista()[s_];
      const float u = (float)i_ / x.amostras;
      float v = 0;
      if (x.f0 > 0) {
        const float f = u < 0.35f ? x.f0 + (x.f1 - x.f0) * (u / 0.35f) : x.f1 + (x.f2 - x.f1) * ((u - 0.35f) / 0.65f);
        const float treme = x.amostras > 12000 ? sinf(i_ * 0.00432f) : 0;  // 11 Hz, só no "cóóó"
        fase_ += f * (1 + 0.012f * treme) / 16000.0f;
        if (fase_ >= 1) fase_ -= 1;
        const float w = 6.2831853f * fase_;
        const float env = (u < 0.08f ? u / 0.08f : u > 0.75f ? (1 - u) / 0.25f : 1.0f) * (1 + 0.1f * treme);
        v = (0.55f * sinf(w) + sinf(2 * w) + 0.5f * sinf(3 * w) + 0.25f * sinf(4 * w)) * env;
      }
      pcm[k] = (int16_t)(v * 5200.0f);
      if (++i_ >= x.amostras) { i_ = 0; s_++; }
    }
  }

 private:
  struct Silaba { int amostras; float f0, f1, f2; };
  static constexpr int N = 7;
  static const Silaba* lista() {
    static const Silaba l[N] = {{2560, 430, 520, 560}, {800, 0, 0, 0}, {2400, 600, 640, 640}, {800, 0, 0, 0},
                                {5760, 700, 900, 840}, {640, 0, 0, 0}, {17600, 760, 860, 390}};
    return l;
  }
  int s_ = N, i_ = 0;
  float fase_ = 0;
};

}  // namespace despertador
