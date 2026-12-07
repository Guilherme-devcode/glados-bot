// eye.cpp — implementação do olho da GLaDOS.
#include "eye.h"
#include <Wire.h>

GladosEye::GladosEye(Adafruit_SSD1306* display) : display_(display) {}

bool GladosEye::begin() {
  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  if (!display_->begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) return false;
  display_->clearDisplay();
  display_->display();
  nextBlink_ = millis() + 2500;
  nextWander_ = millis() + 4000;
  draw();
  return true;
}

void GladosEye::setLook(int x, int y) {
  lookX_ = constrain(x, -10, 10);
  lookY_ = constrain(y, -8, 8);
  draw();
}

void GladosEye::getLook(int& x, int& y) const {
  x = lookX_;
  y = lookY_;
}

void GladosEye::setExpression(EyeExpression e) {
  expression_ = e;
  draw();
}

void GladosEye::setSpeaking(bool speaking) {
  speaking_ = speaking;
  speakPhase_ = 0;
  draw();
}

void GladosEye::setPetMode(bool pet) {
  petMode_ = pet;
  draw();
}

void GladosEye::blinkNow() {
  for (int i = 0; i <= 100; i += 25) { blink_ = i; draw(); delay(25); }
  for (int i = 100; i >= 0; i -= 25) { blink_ = i; draw(); delay(25); }
  blink_ = 0;
  draw();
}

void GladosEye::tick(unsigned long now) {
  if (now > nextBlink_ && blink_ == 0) {
    blinkNow();
    nextBlink_ = now + random(2000, 5000);
  }
  if (now > nextWander_) {
    setLook(random(-10, 11), random(-6, 7));
    nextWander_ = now + random(4000, 9000);
  }
  if (speaking_) {
    speakPhase_ = (speakPhase_ + 1) % 2;
    draw();
  }
}

void GladosEye::draw() {
  display_->clearDisplay();
  if (petMode_) {
    // Dois olhinhos: íris branca cheia, pupila preta, brilho e boquinha.
    display_->fillCircle(44, 30, 10, SSD1306_WHITE);
    display_->fillCircle(84, 30, 10, SSD1306_WHITE);
    display_->fillCircle(44, 30, 4, SSD1306_BLACK);
    display_->fillCircle(84, 30, 4, SSD1306_BLACK);
    display_->fillCircle(42, 28, 1, SSD1306_WHITE);
    display_->fillCircle(82, 28, 1, SSD1306_WHITE);
    // Boquinha: arco, não círculo cheio (um círculo parecia uma boca "O").
    for (int a = 20; a <= 160; a += 10) {
      float rad = a * 3.14159f / 180.0f;
      display_->drawPixel(64 + (int)(6 * cos(rad)), 44 + (int)(6 * sin(rad)),
                          SSD1306_WHITE);
    }
    display_->display();
    return;
  }

  const int cx = 64 + lookX_;
  const int cy = 32 + lookY_;
  const int raioExterno = 28;
  const int raioIris = 19;

  // Pupila: PRETA sobre a íris branca cheia — antes ela era branca
  // sobre a íris só contornada, então não se via pupila nenhuma.
  int raioPupila = 7;
  if (speaking_) raioPupila = (speakPhase_ == 0) ? 9 : 7;
  if (expression_ == EyeExpression::CURIOSA) raioPupila = 9;
  if (expression_ == EyeExpression::SURPRESA) raioPupila = 5;
  if (expression_ == EyeExpression::FELIZ) raioPupila = 9;
  if (expression_ == EyeExpression::BRAVA) raioPupila = 5;

  // Abertura: 100 = aberto, 0 = fechado. Pálpebra é um círculo preto
  // deslocado para cima/baixo, que corta o olho em curva — não um
  // retângulo, que deixava o olho quadrado e torto.
  int abertura = 100 - blink_;
  if (expression_ == EyeExpression::SONO) abertura = min(abertura, 50);
  if (expression_ == EyeExpression::FELIZ) abertura = min(abertura, 78);
  if (expression_ == EyeExpression::SURPRESA) abertura = 100;

  // 1) Anel externo.
  display_->drawCircle(cx, cy, raioExterno, SSD1306_WHITE);
  display_->drawCircle(cx, cy, raioExterno - 1, SSD1306_WHITE);
  // 2) Íris CHEIA (branca) + pupila PRETA + brilho.
  display_->fillCircle(cx, cy, raioIris, SSD1306_WHITE);
  display_->fillCircle(cx, cy, raioPupila, SSD1306_BLACK);
  display_->fillCircle(cx - 3, cy - 3, 2, SSD1306_WHITE);

  // 3) Pálpebras, em curva, por cima da íris.
  int corteTopo = (100 - abertura) * raioExterno / 100;
  if (corteTopo > 0) {
    // Círculo preto centrado acima do olho: a borda dele vira a
    // pálpebra superior, em arco.
    display_->fillCircle(cx, cy - raioExterno - (raioExterno - corteTopo),
                         raioExterno + 2, SSD1306_BLACK);
    if (expression_ == EyeExpression::FELIZ) {
      // Feliz fecha também por baixo: olho "sorrindo".
      display_->fillCircle(cx, cy + raioExterno + 14, raioExterno + 2,
                           SSD1306_BLACK);
    }
  }
  if (expression_ == EyeExpression::BRAVA) {
    // Pálpebra brava: círculo preto deslocado para cima e para a
    // direita — a borda dele corta o olho em diagonal, sem triângulo
    // pontudo e sem linha saindo para fora do anel.
    display_->fillCircle(cx + 10, cy - 32, 24, SSD1306_BLACK);
    display_->drawLine(cx - 16, cy - 20, cx + 16, cy - 11, SSD1306_WHITE);
    display_->drawLine(cx - 16, cy - 19, cx + 16, cy - 10, SSD1306_WHITE);
  }
  if (expression_ == EyeExpression::CURIOSA) {
    // Sobrancelha levantada de um lado só, curta e dentro do anel.
    display_->drawLine(cx - 12, cy - 24, cx + 2, cy - 27, SSD1306_WHITE);
  }
  // SURPRESA não precisa de sobrancelha: olho bem aberto + pupila
  // miúda já dizem tudo, e a linha ficava flutuando fora do anel.

  // 4) Redesenha o anel por cima das pálpebras, para o contorno
  // continuar limpo e redondo.
  display_->drawCircle(cx, cy, raioExterno, SSD1306_WHITE);
  display_->drawCircle(cx, cy, raioExterno - 1, SSD1306_WHITE);
  display_->display();
}
