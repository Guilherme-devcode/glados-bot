#pragma once
// gimbal_logic.h — o pescoço, sem hardware: testado no PC (tests/host/gimbal_test.cpp).
//
// O alvo é a soma de quatro camadas: o olhar, a postura do humor, o gesto em andamento e o
// balanço da fala. Uma mola com freio leva a cabeça até lá: ela acelera e desacelera, em vez
// de andar em passos iguais. A velocidade dos dois servos somada tem teto, porque é a soma
// que derruba a tensão.
#include <math.h>
#include <stdint.h>

// Gestos curtos, não bloqueantes, somados ao olhar atual.
enum class GimbalGesture {
  CONCORDAR, NEGAR, TREMER, CAIR, CURIOSA, PULO,
  BOCEJO, ESPREGUICAR, PROCURAR, DUVIDA, DESPREZO, SUSPIRO, DANCAR, SUSTO, PENSAR, ANIMADA,
  // Passos de dança.
  BALANCO, ROCK, ROBO, GIRO, TWIST, SAMBA, ONDA, VALSA
};
constexpr int kGestos = (int)GimbalGesture::VALSA + 1;

namespace pescoco {

// Graus em relação ao centro. Vertical: positivo desce.
constexpr float PAN_MAX = 55.0f, TILT_MAX = 38.0f;
constexpr float GRAU_X = 3.0f, GRAU_Y = 3.0f;  // por unidade de olhar (x -10..10, y -8..8)
// Quanto cada movimento cresce: suave, normal, amplo.
constexpr float AMPLITUDE[3] = {0.6f, 1.0f, 1.5f};
constexpr float K_OLHAR = 38.0f, K_GESTO = 190.0f, VEL_OLHAR = 120.0f, VEL_GESTO = 330.0f;
constexpr float VEL_SOMA = 430.0f;
// Com o alto-falante tocando sobra menos corrente: motor e som no máximo juntos reiniciam a placa.
constexpr float COM_SOM = 0.5f;
// A dança dura a música inteira. Ampla e no tempo dos outros gestos, só com o USB, ela derrubou a
// tensão em 14 s. Para ir longe sem isso, cada passo dura mais e a velocidade somada tem teto menor.
// Mudou o tempo? As durações do app (DANCAS, em rosto.ts) mudam junto.
constexpr float DANCA_VEL = 0.7f, DANCA_TEMPO = 1.4f;

struct Passo { int8_t pan, tilt; uint16_t ms; };
struct Lista { const Passo* p; int n; };

inline Lista passos(GimbalGesture g) {
#define LISTA(...) { static const Passo l[] = {__VA_ARGS__}; return {l, (int)(sizeof l / sizeof *l)}; }
  switch (g) {
    case GimbalGesture::CONCORDAR: LISTA({0, 13, 170}, {0, -5, 160}, {0, 11, 170}, {0, -2, 140})
    case GimbalGesture::NEGAR: LISTA({18, 0, 180}, {-18, 0, 240}, {16, 0, 240}, {-10, 0, 180})
    case GimbalGesture::TREMER: LISTA({12, 5, 80}, {-12, -5, 80}, {12, -5, 80}, {-12, 5, 80}, {12, 5, 80}, {-12, -5, 80}, {8, 0, 80}, {-6, 0, 80})
    case GimbalGesture::CAIR: LISTA({0, 8, 350}, {4, 20, 650}, {4, 21, 500}, {0, 6, 250})
    case GimbalGesture::CURIOSA: LISTA({15, -9, 550}, {17, -5, 350}, {-10, -8, 500}, {-4, -3, 200})
    case GimbalGesture::PULO: LISTA({0, -19, 130}, {0, 7, 130}, {0, -4, 110})
    // Cabeça para trás devagar, segura, e desaba.
    case GimbalGesture::BOCEJO: LISTA({-2, -10, 500}, {3, -22, 900}, {4, -23, 500}, {0, 9, 450}, {0, 3, 250})
    case GimbalGesture::ESPREGUICAR: LISTA({0, 18, 450}, {-22, 6, 500}, {-14, -18, 600}, {16, -20, 700}, {22, 4, 500}, {0, 0, 200})
    case GimbalGesture::PROCURAR: LISTA({-32, -4, 700}, {-28, 5, 450}, {4, -7, 450}, {32, -4, 700}, {27, 6, 450}, {0, 0, 250})
    case GimbalGesture::DUVIDA: LISTA({9, 8, 400}, {11, -7, 650}, {8, -5, 400})
    // Vira a cara, espera, espia de volta.
    case GimbalGesture::DESPREZO: LISTA({28, -12, 350}, {32, -14, 1100}, {16, -8, 500}, {26, -11, 500})
    case GimbalGesture::SUSPIRO: LISTA({0, -8, 500}, {0, 14, 700}, {0, 10, 400})
    case GimbalGesture::DANCAR: LISTA({-18, 7, 260}, {0, -7, 240}, {18, 7, 260}, {0, -7, 240}, {-22, 9, 260}, {-6, -8, 220}, {22, 9, 260}, {6, -8, 220},
                                      {-18, 7, 240}, {18, 7, 280}, {-18, -9, 280}, {18, -9, 280}, {0, 13, 200}, {0, -5, 180})
    case GimbalGesture::SUSTO: LISTA({-11, -23, 110}, {-13, -20, 260}, {-10, -18, 60}, {-14, -20, 60}, {-10, -18, 60}, {-13, -20, 500}, {0, -6, 300})
    case GimbalGesture::PENSAR: LISTA({14, -10, 900}, {17, -12, 900}, {11, -8, 500})
    case GimbalGesture::ANIMADA: LISTA({-9, -8, 160}, {9, 5, 160}, {-9, -8, 160}, {9, 5, 160}, {0, -5, 160})
    // De um lado para o outro, descendo no meio.
    case GimbalGesture::BALANCO: LISTA({-24, 0, 240}, {0, 10, 240}, {24, 0, 240}, {0, 10, 240}, {-24, 0, 240}, {0, 10, 240}, {24, 0, 240}, {0, 10, 240}, {-24, 0, 240}, {0, 10, 240}, {24, 0, 240}, {0, 0, 200})
    // Bate cabeça: desce com força, sobe rápido, e vai virando.
    case GimbalGesture::ROCK: LISTA({0, 20, 170}, {0, -12, 190}, {0, 20, 170}, {0, -12, 190}, {-14, 20, 170}, {-14, -12, 190}, {-14, 20, 170}, {-14, -12, 190}, {14, 20, 170}, {14, -12, 190}, {14, 20, 170}, {14, -12, 190}, {0, 22, 260}, {0, -4, 200})
    // Trava em cada pose, como máquina.
    case GimbalGesture::ROBO: LISTA({-26, 0, 420}, {-26, -16, 380}, {0, -16, 380}, {26, -16, 380}, {26, 10, 380}, {0, 10, 380}, {0, -10, 200}, {0, 10, 200}, {0, 0, 250})
    // A cabeça desenha dois círculos, um para cada lado.
    case GimbalGesture::GIRO: LISTA({0, -16, 190}, {20, -11, 190}, {28, 0, 190}, {20, 12, 190}, {0, 17, 190}, {-20, 12, 190}, {-28, 0, 190}, {-20, -11, 190}, {0, -16, 240}, {-20, -11, 190}, {-28, 0, 190}, {-20, 12, 190}, {0, 17, 190}, {20, 12, 190}, {28, 0, 190}, {0, 0, 220})
    // Torce curtinho, abaixando e voltando.
    case GimbalGesture::TWIST: LISTA({-15, -10, 160}, {15, -6, 160}, {-15, -1, 160}, {15, 4, 160}, {-15, 9, 160}, {15, 14, 160}, {-15, 14, 160}, {15, 9, 160}, {-15, 4, 160}, {15, -1, 160}, {-15, -6, 160}, {15, -10, 160}, {0, 0, 180})
    // Dois curtos e um longo.
    case GimbalGesture::SAMBA: LISTA({-10, 8, 130}, {8, -5, 130}, {-24, 9, 300}, {10, 8, 130}, {-8, -5, 130}, {24, 9, 300}, {-10, 8, 130}, {8, -5, 130}, {-24, 9, 300}, {10, 8, 130}, {-8, -5, 130}, {24, 9, 300}, {0, -12, 160}, {0, 6, 180})
    // Varre de ponta a ponta, subindo e descendo.
    case GimbalGesture::ONDA: LISTA({-32, 8, 320}, {-20, -12, 240}, {-8, 10, 240}, {6, -12, 240}, {18, 10, 240}, {32, -8, 340}, {18, 10, 240}, {6, -12, 240}, {-8, 10, 240}, {-20, -12, 240}, {0, 0, 260})
    // Um, dois, três: larga e lenta.
    case GimbalGesture::VALSA: LISTA({-28, 12, 460}, {-20, -6, 300}, {-24, -10, 300}, {28, 12, 460}, {20, -6, 300}, {24, -10, 300}, {-28, 12, 460}, {0, -12, 340}, {0, 0, 300})
  }
#undef LISTA
  return {nullptr, 0};
}

class Pescoco {
 public:
  void olhar(float x, float y) { olhaP_ = -lim(x, 10) * GRAU_X; olhaT_ = lim(y, 8) * GRAU_Y; }
  /** Ângulo exato para os lados (positivo à direita), sem somar a postura nem o tamanho do movimento. */
  void mirar(float graus, float y) { olhaP_ = lim(-graus, PAN_MAX) / AMPLITUDE[amp_] - postP_; olhaT_ = lim(y, 8) * GRAU_Y; }
  /** O jeito de segurar a cabeça em cada humor, em unidades de olhar. */
  void postura(float x, float y) { postP_ = -lim(x, 10) * GRAU_X; postT_ = lim(y, 10) * GRAU_Y; }
  void amplitude(int nivel) { amp_ = nivel < 0 ? 0 : nivel > 2 ? 2 : nivel; }
  int amplitude() const { return amp_; }
  /** Parada onde está: o motor faz barulho ao lado do microfone. */
  void quieta(bool q) { quieta_ = q; }
  void gesto(GimbalGesture g) { danca_ = g == GimbalGesture::DANCAR || g >= GimbalGesture::BALANCO; lista_ = passos(g); passo_ = 0; resta_ = lista_.n ? duracao(0) : 0; }
  bool gesticulando() const { return passo_ >= 0; }
  bool dancando() const { return danca_ && passo_ >= 0; }
  /** Fala: a cada sílaba forte, um pequeno acento para um lado. `sorte`: 0..1. */
  void falando(bool sim, float nivel, float sorte) {
    soando_ = sim;
    if (!sim) { falaP_ = falaT_ = 0; acento_ = 0; return; }
    if (acento_ > 0 || nivel < 0.25f) return;
    acento_ = 320 + 500 * sorte;
    falaP_ = (sorte * 2 - 1) * 9.0f;
    falaT_ = (falaT_ > 0 ? -1.0f : 1.0f) * (2.0f + 6.0f * nivel);
  }

  void tick(float dt) {
    if (dt <= 0) return;
    if (dt > 0.05f) dt = 0.05f;
    const float ms = dt * 1000;
    if (acento_ > 0) acento_ -= ms;
    float gp = 0, gt = 0;
    if (passo_ >= 0) {
      gp = lista_.p[passo_].pan; gt = lista_.p[passo_].tilt;
      resta_ -= ms;
      if (resta_ <= 0) { if (++passo_ >= lista_.n) passo_ = -1; else resta_ += duracao(passo_); }
    }
    folga_ += ((soando_ ? COM_SOM : 1.0f) - folga_) * (dt / 0.15f > 1 ? 1 : dt / 0.15f);
    const bool danca = dancando();
    const float amp = AMPLITUDE[amp_];
    const float a = passo_ >= 0 ? amp * folga_ : amp;
    const float teto = VEL_SOMA * (danca ? DANCA_VEL : 1.0f);
    if (!quieta_) {
      alvoP_ = lim((olhaP_ + postP_ - gp + falaP_) * a, PAN_MAX);
      alvoT_ = lim((olhaT_ + postT_ + gt + falaT_) * a, TILT_MAX);
    } else { alvoP_ = pan_; alvoT_ = tilt_; }
    const bool rapido = passo_ >= 0 || acento_ > 0;
    const float k = rapido ? K_GESTO : K_OLHAR, vmax = (rapido ? VEL_GESTO : VEL_OLHAR) * folga_;
    for (float falta = dt; falta > 1e-6f;) {
      const float s = falta < 0.004f ? falta : 0.004f;
      falta -= s;
      const float c = 2.0f * sqrtf(k);
      vp_ = lim(vp_ + (k * (alvoP_ - pan_) - c * vp_) * s, vmax);
      vt_ = lim(vt_ + (k * (alvoT_ - tilt_) - c * vt_) * s, vmax);
      const float soma = fabsf(vp_) + fabsf(vt_);
      if (soma > teto * folga_) { vp_ *= teto * folga_ / soma; vt_ *= teto * folga_ / soma; }
      pan_ = lim(pan_ + vp_ * s, PAN_MAX);
      tilt_ = lim(tilt_ + vt_ * s, TILT_MAX);
    }
  }
  float pan() const { return pan_; }    // graus a partir do centro
  float tilt() const { return tilt_; }
  bool andando() const { return fabsf(vp_) + fabsf(vt_) > 4.0f; }

 private:
  float duracao(int i) const { return lista_.p[i].ms * (danca_ ? DANCA_TEMPO : 1.0f); }
  static float lim(float v, float m) { return v < -m ? -m : v > m ? m : v; }
  float olhaP_ = 0, olhaT_ = 0, postP_ = 0, postT_ = 0, falaP_ = 0, falaT_ = 0, acento_ = 0;
  float alvoP_ = 0, alvoT_ = 0, pan_ = 0, tilt_ = 0, vp_ = 0, vt_ = 0;
  int amp_ = 2, passo_ = -1;
  float resta_ = 0;
  bool quieta_ = false, soando_ = false, danca_ = false;
  float folga_ = 1;
  Lista lista_{nullptr, 0};
};

/** Barulho súbito: muito acima da sala e do instante anterior. Fala cresce aos poucos; batida, não. */
class Estrondo {
 public:
  static constexpr float MINIMO = 5200.0f, SOBRE_PISO = 9.0f, SALTO = 5.0f;
  static constexpr uint32_t DESCANSO_MS = 60000;
  bool quadro(float rms, float piso, uint32_t agora) {
    const float antes = m1_ > m2_ ? m1_ : m2_;
    const bool alto = cheio_ >= 2 && rms > MINIMO && rms > piso * SOBRE_PISO && rms > antes * SALTO;
    m2_ = m1_; m1_ = rms;
    if (cheio_ < 2) cheio_++;
    if (!alto || (ja_ && agora - ultimo_ < DESCANSO_MS)) return false;
    ja_ = true; ultimo_ = agora;
    return true;
  }
  void esquecer() { cheio_ = 0; }

 private:
  float m1_ = 0, m2_ = 0;
  int cheio_ = 0;
  uint32_t ultimo_ = 0;
  bool ja_ = false;
};

}  // namespace pescoco
