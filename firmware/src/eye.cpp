// eye.cpp — motor do olho: parâmetros contínuos + molas + piscada suave.
#include "eye.h"
#include <Wire.h>
#include <math.h>
#include <string.h>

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

// Rigidez (k) e amortecimento (zeta) de cada parâmetro: LT LB AN BRL PU GL RS LX LY.
const float kK[] = {220, 220, 200, 260, 260, 200, 220, 170, 170};
const float kZ[] = {0.8f, 0.8f, 0.8f, 0.7f, 0.75f, 0.9f, 0.55f, 0.85f, 0.85f};

// Atividades (ouvindo, pensando, falando). Mola sem quique, a mesma da fala.
const float kAtivK = 120.0f, kAtivC = 22.0f;
const float kOuvBase = 1.7f, kOuvGanho = 6.0f;    // pupila ouvindo, px
const float kFalaBase = -0.6f, kFalaGanho = 5.5f;  // pupila falando com áudio, px
const float kPenPupila = -1.6f;                    // pupila pensando, px
const float kGiroHz = 0.8f;                        // voltas do arco por segundo
const int kArcoN = 180;                            // passos do arco na volta (2 graus)
const int kArcoPen = 65;                           // tamanho do arco pensando (130 graus)
const float kAtaque = 0.035f, kSoltura = 0.14f;    // suavização do nível, s
const float kSomMin = 0.02f;                       // abaixo disso é silêncio
const int kNivelVenceMs = 300, kSomVenceMs = 1500;

// Diferença com sinal: `agora` pode estar atrasado em relação a um millis()
// lido depois dele no mesmo loop (falar() anima o olho por mais de 1 s).
inline int32_t desde(unsigned long agora, unsigned long t) { return (int32_t)(agora - t); }
// Horário marcado que sobrevive à volta do millis(); 0xFFFFFFFF = nunca.
inline bool venceu(unsigned long agora, unsigned long t) {
  return t != 0xFFFFFFFFUL && desde(agora, t) > 0;
}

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
  t_[LT] = e.lt; t_[LB] = e.lb; t_[AN] = e.an; t_[BRL] = e.br;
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

// Fala nova: esquece o som anterior e, se a pupila já parou, zera a fase
// (zerar com o pulso ainda visível daria um salto).
void GladosEye::comecarFala() {
  som_ = false;
  if (a_[FAL] < 0.02f) speakT_ = 0;
}

void GladosEye::setActivity(EyeActivity a) {
  if (a == activity_) return;
  if (a == EyeActivity::FALANDO && !isSpeaking()) comecarFala();
  activity_ = a;
}

void GladosEye::setSpeaking(bool speaking) {
  if (speaking) {
    if (!isSpeaking()) comecarFala();
    speaking_ = true;
  } else {
    speaking_ = false;
    if (activity_ == EyeActivity::FALANDO) activity_ = EyeActivity::NENHUMA;
  }
}

void GladosEye::setAudioLevel(float nivel) {
  if (!(nivel >= 0.0f)) { nivelOk_ = false; return; }  // negativo ou NaN
  const unsigned long agora = millis();
  nivelAlvo_ = nivel > 1.0f ? 1.0f : nivel;
  nivelOk_ = true; nivelMs_ = agora;
  if (nivelAlvo_ > kSomMin) { som_ = true; somMs_ = agora; }
}

void GladosEye::setPetMode(bool pet) {
  if (pet == petMode_ && pendingPet_ < 0) return;
  if (pendingPet_ == (pet ? 1 : 0)) return;
  pendingPet_ = pet ? 1 : 0;
  startBlink(1.0f, 110, 70, 200, millis());
}

bool GladosEye::showIcon(const char* nome, const char* texto, unsigned ms) {
  int id = icons::find(nome);
  if (id < 0) return false;
  IconReq r; r.id = id; r.text[0] = 0;
  if (texto) icons::sanitize(texto, r.text, (int)sizeof(r.text));
  r.ms = ms ? ms : icons::defaultMs(id);
  if (!ms && r.text[0]) {
    unsigned need = 1500 + 110u * (unsigned)strlen(r.text);
    if (need > r.ms) r.ms = need;
  }
  if (iconActive()) {
    if (qn_ >= kIconQ) return false;
    q_[qn_++] = r;
    return true;
  }
  return startIcon(r, true);
}

bool GladosEye::startIcon(const IconReq& r, bool viaBlink) {
  cur_ = r;
  if (viaBlink) {
    pendingIcon_ = r.id;
    startBlink(1.0f, 100, 50, 200, millis());
  } else {
    icon_ = r.id; iconT0_ = lastMs_;
  }
  return true;
}

void GladosEye::nextIcon(unsigned long now) {
  if (qn_ > 0) {
    IconReq r = q_[0];
    for (int i = 1; i < qn_; i++) q_[i - 1] = q_[i];
    qn_--;
    cur_ = r; icon_ = r.id; iconT0_ = now;
  } else {
    icon_ = -1;
    startBlink(1.0f, 1, 20, 220, now);  // o olho reabre
  }
}

void GladosEye::clearIcons() {
  qn_ = 0; pendingIcon_ = -1;
  if (icon_ >= 0) { icon_ = -1; startBlink(1.0f, 1, 20, 220, millis()); }
}

void GladosEye::startBlink(float peak, unsigned short close, unsigned short hold,
                           unsigned short open, unsigned long now) {
  // Troca pendente (ícone, modo pet) só acontece com o olho bem fechado.
  if (pendingPet_ >= 0 || pendingIcon_ >= 0) peak = 1.0f;
  bl_.active = true; bl_.t0 = now; bl_.from = blink_; bl_.peak = peak;
  bl_.close = close; bl_.hold = hold; bl_.open = open;
}

void GladosEye::blinkNow() { startBlink(1.0f, 85, 25, 150, millis()); }

float GladosEye::pulsoFala() const {
  const float sintetico = 1.0f + 1.3f * sinf(speakT_ * 2.0f * 3.14159f * 3.1f);
  const float peloSom = kFalaBase + kFalaGanho * nivel_;
  return a_[FAL] * (sintetico + (peloSom - sintetico) * a_[AUD]);
}

int GladosEye::pupila() const {
  const float ouvindo = a_[OUV] * (kOuvBase + kOuvGanho * nivel_);
  const int pr = rnd(p_[PU] + pulsoFala() + ouvindo + a_[PEN] * kPenPupila);
  const int max = rnd(19.0f * p_[RS]) - 3;  // sobra sempre um aro de íris
  return pr < 2 ? 2 : (pr > max ? max : pr);
}

// Ouvindo é o anel inteiro e fino; pensando, um arco grosso que gira. Como as
// duas intensidades se cruzam com a mesma mola, um se transforma no outro.
void GladosEye::arco(int& cabeca, int& passos, int& grossura) const {
  passos = rnd(a_[OUV] * kArcoN + a_[PEN] * kArcoPen);
  passos = passos < 0 ? 0 : (passos > kArcoN ? kArcoN : passos);
  grossura = 1 + rnd(2.0f * clampf(a_[PEN], 0, 1));
  cabeca = passos ? rnd(giro_ * kArcoN) % kArcoN : 0;
}

void GladosEye::step(float dt, unsigned long now) {
  // Piscada: desce com seno, segura, sobe com seno (abre mais devagar).
  if (bl_.active) {
    const int32_t ms = desde(now, bl_.t0);
    float e = ms > 0 ? (float)ms : 0.0f;
    // Fechou: aplica as trocas pendentes. Vale mesmo se nenhum quadro cair
    // dentro do "hold", que é mais curto que um quadro nas piscadas de humor.
    if (e >= bl_.close) {
      if (pendingPet_ >= 0) { petMode_ = pendingPet_ == 1; pendingPet_ = -1; }
      if (pendingIcon_ >= 0) { icon_ = pendingIcon_; pendingIcon_ = -1; iconT0_ = now; }
    }
    if (e < bl_.close) {
      blink_ = bl_.from + (bl_.peak - bl_.from) * (0.5f - 0.5f * cosf(3.14159f * e / bl_.close));
    } else if (e < bl_.close + bl_.hold) {
      blink_ = bl_.peak;
    } else if (e < bl_.close + bl_.hold + bl_.open) {
      float x = (e - bl_.close - bl_.hold) / bl_.open;
      blink_ = bl_.peak * (0.5f + 0.5f * cosf(3.14159f * x));
    } else {
      blink_ = 0; bl_.active = false;
    }
  }
  // Atividade: só os alvos mudam; as molas fazem o resto.
  if (nivelOk_ && desde(now, nivelMs_) > kNivelVenceMs) nivelOk_ = false;
  if (som_ && desde(now, somMs_) > kSomVenceMs) som_ = false;
  const EyeActivity at = activity();
  const float alvo[NATIV] = {
      at == EyeActivity::OUVINDO ? 1.0f : 0.0f, at == EyeActivity::PENSANDO ? 1.0f : 0.0f,
      at == EyeActivity::FALANDO ? 1.0f : 0.0f, nivelOk_ && som_ ? 1.0f : 0.0f};
  const float nivelAlvo = nivelOk_ ? nivelAlvo_ : 0.0f;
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
    for (int i = 0; i < NATIV; i++) {
      av_[i] += (kAtivK * (alvo[i] - a_[i]) - kAtivC * av_[i]) * s;
      a_[i] += av_[i] * s;
    }
    // Nível: sobe rápido (ataque), desce devagar (soltura).
    nivel_ += (nivelAlvo - nivel_) * s / (nivelAlvo > nivel_ ? kAtaque : kSoltura);
  }
  if (at == EyeActivity::FALANDO) speakT_ += dt;
  // O arco segue girando enquanto some, senão pareceria travar.
  if (at == EyeActivity::PENSANDO || a_[PEN] > 0.01f) {
    giro_ += kGiroHz * dt;
    giro_ -= floorf(giro_);
  }
}

void GladosEye::tick(unsigned long now) {
  // Comportamento automático: piscada (às vezes dupla), olhar vago, microssacadas.
  if (venceu(now, nextBlink_) && !bl_.active && !iconActive()) {
    blinkNow();
    if (doubleBlink_) { doubleBlink_ = false; nextBlink_ = now + random(2000, 5000); }
    else if (random(100) < 15) { doubleBlink_ = true; nextBlink_ = now + 260; }
    else nextBlink_ = now + random(2000, 5000);
  }
  if (venceu(now, nextWander_)) {
    // Ouvindo, ela presta atenção: o olhar quase não passeia.
    const bool ouvindo = activity() == EyeActivity::OUVINDO;
    lookX_ = ouvindo ? random(-2, 3) : random(-10, 11);
    lookY_ = ouvindo ? random(-1, 2) : random(-6, 7);
    nextWander_ = now + random(1800, 5000);
    applyTargets();
  }
  if (venceu(now, nextJit_)) {
    jitX_ = (random(3) - 1) * 0.7f;
    jitY_ = (random(3) - 1) * 0.5f;
    nextJit_ = now + random(300, 1000);
    applyTargets();
  }

  if (desde(now, lastMs_) < kFrameMs) return;
  float dt = (now - lastMs_) / 1000.0f;
  if (dt > 0.05f) dt = 0.05f;
  lastMs_ = now;
  step(dt, now);
  if (icon_ >= 0 && now - iconT0_ >= cur_.ms) nextIcon(now);
  draw();
}

void GladosEye::draw() {
  // Só manda para o OLED se o quadro mudou (poupa o barramento I2C).
  if (icon_ >= 0) {
    display_->clearDisplay();
    renderIcon();
    display_->display();
    sujo_ = true;
    return;
  }
  // A assinatura junta só o que muda pixel, na precisão em que é desenhado:
  // um nível de som que treme menos de 1 px não redesenha nada.
  uint32_t sig = petMode_ ? 1 : 0;
  auto junta = [&sig](int v) { sig = sig * 31 + (uint32_t)v; };
  int cabeca, passos, grossura;
  arco(cabeca, passos, grossura);
  junta(rnd(blink_ * 240.0f));
  junta(cabeca * 1024 + passos * 4 + grossura);
  if (petMode_) {
    junta(rnd(p_[LX] * 20.0f)); junta(rnd(p_[LY] * 20.0f));
    junta(rnd(pulsoFala() * 4.0f));
    junta(rnd(a_[OUV] * (1.0f + 2.0f * nivel_) * 8.0f));
    junta(rnd(a_[PEN] * 40.0f));
  } else {
    junta(rnd(p_[LX])); junta(rnd(p_[LY]));
    junta(rnd(28.0f * p_[RS])); junta(rnd(19.0f * p_[RS]));
    junta(pupila()); junta(p_[GL] > 0.5f);
    junta(rnd(p_[BRL] * 40.0f)); junta(rnd(p_[AN] * 960.0f));
    junta(rnd(p_[LT] * 960.0f)); junta(rnd(p_[LB] * 960.0f));
  }
  if (!sujo_ && sig == lastSig_) return;
  lastSig_ = sig;
  sujo_ = false;
  display_->clearDisplay();
  if (petMode_) renderPet(); else render();
  display_->display();
}

void GladosEye::renderIcon() {
  float t = (float)(lastMs_ - iconT0_) / 1000.0f;
  float dur = cur_.ms / 1000.0f;
  float in = t >= 0.4f ? 1.0f : 1.0f - expf(-7.0f * (t / 0.4f)) * cosf(11.0f * (t / 0.4f));
  if (t <= 0) in = 0;
  float u = (t - (dur - 0.2f)) / 0.2f; u = u < 0 ? 0 : (u > 1 ? 1 : u);
  float out = 1.0f - u * u * (3.0f - 2.0f * u);
  bool lab = cur_.text[0] != 0;
  float s = (lab ? 0.7f : 1.0f) * in * out;
  float cx = lab ? 27.0f : 64.0f;
  if (s > 0.02f) icons::draw(display_, icon_, t, cx, 32.0f, s);
  if (lab && out > 0.99f) {
    int n = (int)floorf((t - 0.35f) * 16.0f);
    if (n > 0) icons::drawLabel(display_, cur_.text, n, lab ? 56 : 0, 126, 32);
  }
}

// Arco no vão entre o anel e a íris (sempre dentro da tela), mais grosso na
// cabeça e afinando até a ponta.
void GladosEye::renderArco(int cx, int cy, int r) {
  int cabeca, passos, grossura;
  arco(cabeca, passos, grossura);
  for (int i = 0; i < passos; i++) {
    const float ang = (cabeca - i) * (2.0f * 3.14159265f / kArcoN) - 3.14159265f / 2.0f;
    const float ca = cosf(ang), sa = sinf(ang);
    const int g = 1 + rnd((grossura - 1) * (1.0f - (float)i / passos));
    for (int k = 0; k < g; k++) {
      const int rr = r - (g - 1) / 2 + k;
      display_->drawPixel(cx + rnd(rr * ca), cy + rnd(rr * sa), SSD1306_WHITE);
    }
  }
}

void GladosEye::render() {
  const uint16_t W = SSD1306_WHITE, B = SSD1306_BLACK;
  const int cx = 64 + rnd(p_[LX]);
  const int cy = 32 + rnd(p_[LY]);
  const int R = rnd(28.0f * p_[RS]);
  const int RI = rnd(19.0f * p_[RS]);
  const int pr = pupila();

  display_->drawCircle(cx, cy, R, W);
  display_->drawCircle(cx, cy, R - 1, W);
  display_->fillCircle(cx, cy, RI, W);
  display_->fillCircle(cx, cy, pr, B);
  display_->fillCircle(cx - 3, cy - 3, p_[GL] > 0.5f ? 3 : 2, W);
  if (p_[GL] > 0.5f) display_->fillCircle(cx + 6, cy + 5, 1, W);

  renderArco(cx, cy, rnd((R - 1 + RI) / 2.0f));

  // Sobrancelha (curiosa): linha solta acima do anel; some ao piscar.
  if (p_[BRL] > 0.25f && blink_ < 0.25f) {
    int off = rnd((1.0f - p_[BRL]) * 5.0f);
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
  // Pensando, os olhinhos dão voltas; ouvindo, as pupilas crescem com o som.
  int cabeca, passos, grossura;
  arco(cabeca, passos, grossura);
  const float ang = cabeca * (2.0f * 3.14159265f / kArcoN) - 3.14159265f / 2.0f;
  const float volta = 4.0f * a_[PEN];
  const int qx = rnd(p_[LX] * 0.3f * (1.0f - a_[PEN]) + volta * cosf(ang));
  const int qy = rnd(p_[LY] * 0.3f * (1.0f - a_[PEN]) + volta * sinf(ang));
  const int qr = 4 + rnd(a_[OUV] * (1.0f + 2.0f * nivel_));
  const int olhos[2] = {44, 84};
  for (int i = 0; i < 2; i++) {
    const int x0 = olhos[i] + ox, y0 = 30 + oy;
    display_->fillCircle(x0, y0, 10, W);
    display_->fillCircle(x0 + qx, y0 + qy, qr, B);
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
  // Boquinha em arco; abre com a fala e encolhe quando ela ouve ou pensa.
  const int r = 6 + rnd(pulsoFala() - 2.0f * (a_[OUV] + a_[PEN]));
  for (int a = 20; a <= 160; a += 10) {
    float q = a * 3.14159f / 180.0f;
    display_->drawPixel(64 + (int)(r * cosf(q)), 44 + (int)(r * sinf(q)), W);
  }
}
