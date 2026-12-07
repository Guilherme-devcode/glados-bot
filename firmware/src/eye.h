#pragma once
// eye.h — o olho da GLaDOS no OLED 128x64 (monocromático).
// Desenha: círculo externo, íris, pupila, piscada, olhar (x/y),
// expressões e dilatação da pupila enquanto "fala".
#include <Adafruit_SSD1306.h>
#include "config.h"

enum class EyeExpression {
  NORMAL,
  BRAVA,
  SONO,
  SURPRESA,
  FELIZ,
  CURIOSA
};

class GladosEye {
 public:
  explicit GladosEye(Adafruit_SSD1306* display);
  bool begin();  // false se o OLED não responder no endereço configurado
  void draw();
  void tick(unsigned long now);  // piscada automática + olhar vago
  void blinkNow();
  void setLook(int x, int y);  // x: -10..10, y: -8..8
  void getLook(int& x, int& y) const;
  void setExpression(EyeExpression e);
  EyeExpression expression() const { return expression_; }
  void setSpeaking(bool speaking);
  bool isSpeaking() const { return speaking_; }
  void setPetMode(bool pet);  // true = dois olhinhos neutros (modo PET)
  bool petMode() const { return petMode_; }

 private:
  Adafruit_SSD1306* display_;
  int lookX_ = 0, lookY_ = 0;
  int blink_ = 0;  // 0 = aberto, 100 = fechado
  bool speaking_ = false;
  int speakPhase_ = 0;
  EyeExpression expression_ = EyeExpression::NORMAL;
  bool petMode_ = false;
  unsigned long nextBlink_ = 0;
  unsigned long nextWander_ = 0;
};
