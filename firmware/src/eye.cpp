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
    display_->fillCircle(44, 32, 9, SSD1306_WHITE);
    display_->fillCircle(84, 32, 9, SSD1306_WHITE);
    display_->fillCircle(44, 32, 4, SSD1306_BLACK);
    display_->fillCircle(84, 32, 4, SSD1306_BLACK);
    display_->display();
    return;
  }

  const int cx = 64 + lookX_;
  const int cy = 32 + lookY_;
  const int raioExterno = 28;
  const int raioIris = 19;
  // Pupila dilata enquanto fala, e um pouco quando curiosa/surpresa.
  int raioPupila = 7;
  if (speaking_) raioPupila = (speakPhase_ == 0) ? 10 : 8;
  if (expression_ == EyeExpression::CURIOSA) raioPupila = 9;
  if (expression_ == EyeExpression::SURPRESA) raioPupila = 10;

  int abertura = 100 - blink_;
  if (expression_ == EyeExpression::SONO) abertura = min(abertura, 45);
  if (expression_ == EyeExpression::FELIZ) abertura = min(abertura, 60);
  if (expression_ == EyeExpression::SURPRESA) abertura = 100;

  display_->drawCircle(cx, cy, raioExterno, SSD1306_WHITE);
  display_->drawCircle(cx, cy, raioExterno - 1, SSD1306_WHITE);
  display_->drawCircle(cx, cy, raioIris, SSD1306_WHITE);
  display_->fillCircle(cx, cy, raioPupila, SSD1306_WHITE);

  if (expression_ == EyeExpression::BRAVA) {
    display_->drawLine(cx - 26, cy - 22, cx + 26, cy - 10, SSD1306_WHITE);
    display_->drawLine(cx - 26, cy - 21, cx + 26, cy - 9, SSD1306_WHITE);
  }
  if (expression_ == EyeExpression::CURIOSA) {
    // Sobrancelha levantada de um lado só. Ela está julgando, mas com interesse.
    display_->drawLine(cx - 20, cy - 24, cx + 4, cy - 26, SSD1306_WHITE);
  }

  int corte = (100 - abertura) * raioExterno / 100;
  if (corte > 0) {
    display_->fillRect(0, 0, 128, cy - raioExterno + corte, SSD1306_BLACK);
    display_->fillRect(0, cy + raioExterno - corte, 128, 64, SSD1306_BLACK);
    display_->drawCircle(cx, cy, raioExterno, SSD1306_WHITE);
  }

  display_->setTextSize(1);
  display_->setTextColor(SSD1306_WHITE);
  display_->setCursor(4, 56);
  display_->print("GLaDOS");
  display_->display();
}
