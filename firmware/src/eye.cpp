// eye.cpp — motor do olho: parâmetros contínuos + molas + piscada suave.
#include "eye.h"
#include <Wire.h>
#include <math.h>

namespace {

const int kFrameMs = 33;  // ~30 quadros por segundo

// Alvos por expressão (na ordem do enum EyeExpression).
// lt/lb = pálpebra de cima/baixo (0..1), an = raiva, br = sobrancelha,
// pu = pupila (px), gl = brilho extra, rs = escala do olho,
// bx/by = desvio de olhar causado pelo humor.
struct Alvo { float lt, lb, an, br, pu, gl, rs, bx, by; };
const Alvo kExpr[] = {
    /* NORMAL    */ {0.00f, 0.00f, 0, 0, 7.0f, 0, 1.00f, 0, 0},
    /* BRAVA     */ {0.10f, 0.00f, 1, 0, 5.0f, 0, 1.00f, 0, -2},
    /* SONO      */ {0.50f, 0.10f, 0, 0, 6.0f, 0, 1.00f, 0, 4},
    /* SURPRESA  */ {0.00f, 0.00f, 0, 0, 4.5f, 0, 1.08f, 0, 0},
    /* FELIZ     */ {0.06f, 0.55f, 0, 0, 9.0f, 0, 1.00f, 0, 0},
    /* CURIOSA   */ {0.04f, 0.00f, 0, 1, 9.0f, 0, 1.00f, -4, -1},
    /* ENTEDIADA */ {0.40f, 0.00f, 0, 0, 6.5f, 0, 1.00f, 4, 3},
    /* CARINHOSA */ {0.05f, 0.38f, 0, 0, 10.0f, 1, 1.00f, 0, 0},
};

// Rigidez (k) e amortecimento (zeta) de cada parâmetro: LT LB AN BR PU GL RS LX LY.
const float kK[] = {220, 220, 200, 260, 260, 200, 220, 170, 170};
const float kZ[] = {0.8f, 0.8f, 0.8f, 0.7f, 0.75f, 0.9f, 0.55f, 0.85f, 0.85f};

inline int rnd(float x) { return (int)floorf(x + 0.5f); }  // igual ao Math.round do JS
inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float frand() { return random(10000) / 10000.0f; }

}  // namespace

GladosEye::GladosEye(Adafruit_SSD1306* display) : display_(display) {
  for (int i = 0; i < NPARAM; i++) p_[i] = v_[i] = t_[i] = 0;
  applyTargets();
  for (int i = 0; i < NPARAM; i++) p_[i] = t_[i];
}

bool GladosEye::begin() {
  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  if (!display_->begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) return false;
  display_->clearDisplay();
  display_->display();
  unsigned long now = millis();
  nextBlink_ = now + 2500;
  nextWander_ = now + 4000;
  nextJit_ = now + 600;
  lastMs_ = now;
  draw();
  return true;
}

void GladosEye::applyTargets() {
  const Alvo& e = kExpr[(int)expression_];
  t_[LT] = e.lt; t_[LB] = e.lb; t_[AN] = e.an; t_[BR] = e.br;
  t_[PU] = e.pu; t_[GL] = e.gl; t_[RS] = e.rs;
  t_[LX] = clampf((float)lookX_, -10, 10) + e.bx + jitX_;
  t_[LY] = clampf((float)lookY_, -8, 8) + e.by + jitY_;
}

void GladosEye::setLook(int x, int y) {
  lookX_ = constrain(x, -10, 10);
  lookY_ = constrain(y, -8, 8);
  applyTargets();
}

void GladosEye::getLook(int& x, int& y) const { x = lookX_; y = lookY_; }

void GladosEye::setExpression(EyeExpression e) {
  if (e == expression_) return;
  expression_ = e;
  applyTargets();
  // Piscada curta e rasa: esconde o ponto mais "feio" do morph.
  startBlink(0.7f, 100, 10, 200, millis());
}

void GladosEye::setSpeaking(bool speaking) {
  speaking_ = speaking;
  if (speaking) speakT_ = 0;
}

void GladosEye::setPetMode(bool pet) {
  if (pet == petMode_ && pendingPet_ < 0) return;
  if (pendingPet_ == (pet ? 1 : 0)) return;
  pendingPet_ = pet ? 1 : 0;
  startBlink(1.0f, 110, 70, 200, millis());
}

void GladosEye::startBlink(float peak, unsigned short close, unsigned short hold,
                           unsigned short open, unsigned long now) {
  bl_.active = true; bl_.t0 = now; bl_.peak = peak;
  bl_.close = close; bl_.hold = hold; bl_.open = open;
}

void GladosEye::blinkNow() { startBlink(1.0f, 85, 25, 150, millis()); }

float GladosEye::pulse() const {
  return speakAmt_ * (1.0f + 1.3f * sinf(speakT_ * 2.0f * 3.14159f * 3.1f));
}

void GladosEye::step(float dt, unsigned long now) {
  // Piscada: desce com seno, segura, sobe com seno (abre mais devagar).
  if (bl_.active) {
    float e = (float)(now - bl_.t0);
    if (e < bl_.close) {
      blink_ = bl_.peak * (0.5f - 0.5f * cosf(3.14159f * e / bl_.close));
    } else if (e < bl_.close + bl_.hold) {
      blink_ = bl_.peak;
      if (pendingPet_ >= 0) { petMode_ = pendingPet_ == 1; pendingPet_ = -1; }
    } else if (e < bl_.close + bl_.hold + bl_.open) {
      float x = (e - bl_.close - bl_.hold) / bl_.open;
      blink_ = bl_.peak * (0.5f + 0.5f * cosf(3.14159f * x));
    } else {
      blink_ = 0; bl_.active = false;
    }
  }
  // Molas em subpassos de 4 ms: estável em qualquer taxa de quadros.
  float left = dt;
  const float h = 0.004f;
  while (left > 1e-6f) {
    float s = left < h ? left : h;
    left -= s;
    for (int i = 0; i < NPARAM; i++) {
      float c = 2.0f * kZ[i] * sqrtf(kK[i]);
      v_[i] += (kK[i] * (t_[i] - p_[i]) - c * v_[i]) * s;
      p_[i] += v_[i] * s;
    }
    float sa = (speaking_ ? 1.0f : 0.0f) - speakAmt_;
    speakV_ += (120.0f * sa - 22.0f * speakV_) * s;
    speakAmt_ += speakV_ * s;
  }
  if (speaking_) speakT_ += dt;
}

void GladosEye::tick(unsigned long now) {
  // Comportamento automático: piscada (às vezes dupla), olhar vago, microssacadas.
  if (now > nextBlink_ && !bl_.active) {
    blinkNow();
    if (doubleBlink_) { doubleBlink_ = false; nextBlink_ = now + random(2000, 5000); }
    else if (random(100) < 15) { doubleBlink_ = true; nextBlink_ = now + 260; }
    else nextBlink_ = now + random(2000, 5000);
  }
  if (now > nextWander_) {
    lookX_ = random(-10, 11);
    lookY_ = random(-6, 7);
    nextWander_ = now + random(1800, 5000);
    applyTargets();
  }
  if (now > nextJit_) {
    jitX_ = (random(3) - 1) * 0.7f;
    jitY_ = (random(3) - 1) * 0.5f;
    nextJit_ = now + random(300, 1000);
    applyTargets();
  }

  if (now - lastMs_ < (unsigned long)kFrameMs) return;
  float dt = (now - lastMs_) / 1000.0f;
  if (dt > 0.05f) dt = 0.05f;
  lastMs_ = now;
  step(dt, now);
  draw();
}

void GladosEye::draw() {
  // Só manda para o OLED se o quadro mudou (poupa o barramento I2C).
  long sig = petMode_ ? 1 : 0;
  for (int i = 0; i < NPARAM; i++) sig = sig * 31 + rnd(p_[i] * 20.0f);
  sig = sig * 31 + rnd(blink_ * 60.0f);
  sig = sig * 31 + rnd(pulse() * 20.0f);
  if (sig == lastSig_) return;
  lastSig_ = sig;
  display_->clearDisplay();
  if (petMode_) renderPet(); else render();
  display_->display();
}

void GladosEye::render() {
  const uint16_t W = SSD1306_WHITE, B = SSD1306_BLACK;
  const int cx = 64 + rnd(p_[LX]);
  const int cy = 32 + rnd(p_[LY]);
  const int R = rnd(28.0f * p_[RS]);
  const int RI = rnd(19.0f * p_[RS]);
  int pr = rnd(p_[PU] + pulse());
  if (pr < 2) pr = 2;

  display_->drawCircle(cx, cy, R, W);
  display_->drawCircle(cx, cy, R - 1, W);
  display_->fillCircle(cx, cy, RI, W);
  display_->fillCircle(cx, cy, pr, B);
  display_->fillCircle(cx - 3, cy - 3, p_[GL] > 0.5f ? 3 : 2, W);
  if (p_[GL] > 0.5f) display_->fillCircle(cx + 6, cy + 5, 1, W);

  // Sobrancelha (curiosa): linha solta acima do anel; some ao piscar.
  if (p_[BR] > 0.25f && blink_ < 0.25f) {
    int off = rnd((1.0f - p_[BR]) * 5.0f);
    display_->drawLine(cx - 16, cy - R - 1 + off, cx + 4, cy - R - 4 + off, W);
  }

  // Pálpebras: cortam o olho inteiro (anel e íris) e ganham uma borda branca.
  const float u = clampf(p_[LT] + blink_ * (1 - p_[LT]), 0, 1);
  const float l = clampf(p_[LB] + blink_ * (1 - p_[LB]), 0, 1);
  const float an = clampf(p_[AN], 0, 1);
  const int R2 = R + 2;
  const float kb = 1.0f - blink_;
  if (u > 0.01f || l > 0.01f || an > 0.01f) {
    for (int dx = -R2; dx <= R2; dx++) {
      const int x = cx + dx;
      const float t = clampf((float)dx / R, -1, 1);
      const float arc = 1 - t * t;
      float yT = cy - R2 + R2 * u + an * (14.5f + 0.28f * dx) * kb;
      float yB = cy + R2 - R2 * l - arc * p_[LB] * kb * 10.0f;
      if (yT > yB) { yT = yB = (yT + yB) / 2; }
      const int iT = rnd(yT), iB = rnd(yB);
      if (iT > cy - R2) display_->drawFastVLine(x, cy - R2, iT - (cy - R2), B);
      if (iB < cy + R2) display_->drawFastVLine(x, iB + 1, cy + R2 - iB, B);
      if ((u > 0.03f || an > 0.03f) && dx * dx + (iT - cy) * (iT - cy) <= R * R) {
        display_->drawPixel(x, iT, W);
        if (an > 0.5f) display_->drawPixel(x, iT + 1, W);
      }
      if (l > 0.03f && dx * dx + (iB - cy) * (iB - cy) <= R * R) display_->drawPixel(x, iB, W);
    }
  }
}

void GladosEye::renderPet() {
  const uint16_t W = SSD1306_WHITE, B = SSD1306_BLACK;
  const int ox = rnd(p_[LX] * 0.4f), oy = rnd(p_[LY] * 0.4f);
  const int qx = rnd(p_[LX] * 0.3f), qy = rnd(p_[LY] * 0.3f);
  const int olhos[2] = {44, 84};
  for (int i = 0; i < 2; i++) {
    const int x0 = olhos[i] + ox, y0 = 30 + oy;
    display_->fillCircle(x0, y0, 10, W);
    display_->fillCircle(x0 + qx, y0 + qy, 4, B);
    display_->fillCircle(x0 + qx - 2, y0 + qy - 2, 1, W);
    if (blink_ > 0.01f) {
      const int iT = rnd(y0 - 11 + 11 * blink_), iB = rnd(y0 + 11 - 11 * blink_);
      for (int x = x0 - 11; x <= x0 + 11; x++) {
        if (iT > y0 - 11) display_->drawFastVLine(x, y0 - 11, iT - (y0 - 11), B);
        if (iB < y0 + 11) display_->drawFastVLine(x, iB + 1, y0 + 11 - iB, B);
        if (blink_ > 0.9f) display_->drawPixel(x, iT, W);
      }
    }
  }
  // Boquinha em arco; abre um pouco ao falar.
  const int r = 6 + rnd(pulse());
  for (int a = 20; a <= 160; a += 10) {
    float q = a * 3.14159f / 180.0f;
    display_->drawPixel(64 + (int)(r * cosf(q)), 44 + (int)(r * sinf(q)), W);
  }
}
