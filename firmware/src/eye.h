#pragma once
// eye.h — o olho da GLaDOS no OLED 128x64 (monocromático).
//
// O rosto é um conjunto de PARÂMETROS contínuos (pálpebras, raiva,
// sobrancelha, pupila, tamanho, olhar). Cada humor define alvos; os
// parâmetros chegam neles por molas amortecidas, então toda troca de
// rosto é um movimento suave, com um leve "arrasto" no fim, em vez de
// um corte. A piscada fecha o olho inteiro (anel e íris) e abre mais
// devagar do que fecha. Tudo é não bloqueante: nenhum delay().
//
// O mesmo motor roda na prévia (simulator/faces_preview.html); se
// mudar constantes aqui, mude lá também.
#include <Adafruit_SSD1306.h>
#include "config.h"

enum class EyeExpression {
  NORMAL,
  BRAVA,
  SONO,
  SURPRESA,
  FELIZ,
  CURIOSA,
  ENTEDIADA,
  CARINHOSA
};

class GladosEye {
 public:
  explicit GladosEye(Adafruit_SSD1306* display);
  bool begin();  // false se o OLED não responder no endereço configurado
  void draw();   // desenha agora (ignora o limite de quadros)
  // Chame a cada volta do loop(): anima molas, piscada automática e olhar
  // vago, e redesenha a ~30 quadros por segundo quando algo muda.
  void tick(unsigned long now);
  void blinkNow();  // não bloqueia
  void setLook(int x, int y);  // x: -10..10, y: -8..8 (alvo; o olho desliza até lá)
  void getLook(int& x, int& y) const;
  void setExpression(EyeExpression e);  // morph suave + piscada curta de transição
  EyeExpression expression() const { return expression_; }
  void setSpeaking(bool speaking);  // a pupila pulsa enquanto fala
  bool isSpeaking() const { return speaking_; }
  void setPetMode(bool pet);  // dois olhinhos; a troca é mascarada por uma piscada
  bool petMode() const { return petMode_; }

 private:
  enum { LT, LB, AN, BR, PU, GL, RS, LX, LY, NPARAM };
  struct Blink {
    bool active = false;
    unsigned long t0 = 0;
    float peak = 1.0f;
    unsigned short close = 85, hold = 25, open = 150;
  };

  Adafruit_SSD1306* display_;
  float p_[NPARAM], v_[NPARAM], t_[NPARAM];
  int lookX_ = 0, lookY_ = 0;      // olhar pedido (alvo)
  float jitX_ = 0, jitY_ = 0;      // microssacadas
  float blink_ = 0;                // 0 aberto .. 1 fechado
  Blink bl_;
  bool speaking_ = false;
  float speakAmt_ = 0, speakV_ = 0, speakT_ = 0;
  EyeExpression expression_ = EyeExpression::NORMAL;
  bool petMode_ = false;
  int pendingPet_ = -1;            // -1 nada; 0/1 = modo a aplicar com o olho fechado
  unsigned long lastMs_ = 0;
  unsigned long nextBlink_ = 0, nextWander_ = 0, nextJit_ = 0;
  bool doubleBlink_ = false;
  long lastSig_ = -1;

  void applyTargets();
  void startBlink(float peak, unsigned short close, unsigned short hold,
                  unsigned short open, unsigned long now);
  void step(float dt, unsigned long now);
  float pulse() const;
  void render();
  void renderPet();
};
