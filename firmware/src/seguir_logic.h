#pragma once
// seguir_logic.h — acompanhar com a cabeça o que chega perto do sensor de gestos. Sem Arduino:
// testado no PC (tests/host/seguir_test.cpp).
//
// O sensor dá só o centro, o tamanho e o brilho de um vulto, até uns 15 a 20 cm. Não sabe o que é.
// Ele gira com a cabeça para os lados, mas não sobe nem desce com ela (fica no suporte de baixo).
// Então, para os lados, a direção do vulto é o ângulo da cabeça mais o desvio visto; em altura, só o desvio.
#include <stdint.h>

namespace seguir {

constexpr int CENTRO = 1856;             // o centro vai de 0 a 3712; 0 é à direita e em cima
// A mesa ou a base do robô aparece como uma mancha de até 30 pixels no limite de baixo.
constexpr int ENTRA = 45, FICA = 34;     // pixels acesos, de 900
constexpr uint32_t FIRMAR_MS = 150;      // um reflexo de uma leitura não vira a cabeça
constexpr uint32_t SOLTAR_MS = 1200;     // sumiu: segura o olhar um instante
constexpr uint32_t ENJOAR_MS = 20000;    // uma caneca parada não prende o olhar para sempre
constexpr int MEXEU_Y = 350;             // isso já conta como movimento
constexpr float MEXEU_GRAUS = 7.0f;
constexpr float MEIO_CAMPO = 22.0f;      // graus do centro à borda; abaixo do real, para não passar do ponto
constexpr float ATRASO_S = 0.10f;        // o servo chega depois do comando
constexpr float SUAVE_S = 0.12f;         // constante do filtro

class Seguidor {
 public:
  void ligar(bool v) { if (ligado_ != v) { ligado_ = v; largar(); } }
  bool ligado() const { return ligado_; }
  void inverter(bool x, bool y) { invX_ = x; invY_ = y; }
  bool invX() const { return invX_; }
  bool invY() const { return invY_; }
  bool seguindo() const { return seguindo_; }
  float x() const { return x_; }  // para o olho, que vai na cabeça: -10 (esquerda) a 10
  float graus() const { return g_; }  // para a cabeça: ângulo a partir da frente, positivo à direita
  float y() const { return y_; }  // -8 (cima) a 8

  /** Uma leitura do sensor. `cabeca`: para onde ela aponta agora, em graus, positivo à direita. */
  void quadro(int cx, int cy, int tamanho, uint32_t agora, float cabeca) {
    const uint32_t passou = visto_ ? agora - antes_ : 0;
    const float dt = passou / 1000.0f;
    cab_ = visto_ ? cab_ + (cabeca - cab_) * dt / (ATRASO_S + dt) : cabeca;
    antes_ = agora; visto_ = true;
    if (!ligado_) return;
    if (tamanho < (perto_ ? FICA : ENTRA)) {
      if (perto_) { perto_ = false; sumiu_ = agora; }
      if (agora - sumiu_ > SOLTAR_MS) { seguindo_ = false; enjoada_ = false; }
      return;
    }
    const float ax = alvo(cx, 10.0f, !invX_), ay = alvo(cy, 8.0f, invY_), ag = cab_ + ax / 10.0f * MEIO_CAMPO;
    if (!perto_) {
      perto_ = true;
      desde_ = agora;
      if (!seguindo_ && !enjoada_) mexer(ag, cy, agora);
    }
    if (ag - refG_ > MEXEU_GRAUS || refG_ - ag > MEXEU_GRAUS || dist(cy, refY_) > MEXEU_Y) { mexer(ag, cy, agora); enjoada_ = false; }
    if (seguindo_ && agora - mexeu_ > ENJOAR_MS) { seguindo_ = false; enjoada_ = true; }
    if (enjoada_ || agora - desde_ < FIRMAR_MS) return;
    if (!seguindo_) { seguindo_ = true; x_ = ax; y_ = ay; g_ = ag; return; }
    const float k = dt / (SUAVE_S + dt);
    g_ += (ag - g_) * k;
    x_ += (ax - x_) * k;
    y_ += (ay - y_) * k;
  }

 private:
  static int dist(int a, int b) { return a > b ? a - b : b - a; }
  static float alvo(int c, float m, bool troca) {
    float v = (float)(c - CENTRO) / CENTRO * m;
    if (troca) v = -v;
    return v < -m ? -m : v > m ? m : v;
  }
  void mexer(float g, int cy, uint32_t agora) { refG_ = g; refY_ = cy; mexeu_ = agora; }
  void largar() { perto_ = seguindo_ = enjoada_ = false; }

  bool ligado_ = true, invX_ = false, invY_ = false;
  bool visto_ = false, perto_ = false, seguindo_ = false, enjoada_ = false;
  uint32_t antes_ = 0, desde_ = 0, sumiu_ = 0, mexeu_ = 0;
  int refY_ = 0;
  float refG_ = 0, cab_ = 0, x_ = 0, y_ = 0, g_ = 0;
};

}  // namespace seguir
