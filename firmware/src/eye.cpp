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
// bx/by = desvio de olhar causado pelo humor, tr = tristeza (a pálpebra cai nas
// pontas), bo = boca do modo pet (1 sorriso, 0 reta, negativo para baixo).
struct Alvo { float lt, lb, an, br, pu, gl, rs, bx, by, tr, bo; };
const Alvo kExpr[] = {
    /* NORMAL    */ {0.00f, 0.00f, 0, 0, 7.0f, 0, 1.00f, 0, 0, 0, 1.0f},
    /* BRAVA     */ {0.10f, 0.00f, 1, 0, 5.0f, 0, 1.00f, 0, -2, 0, -0.8f},
    /* SONO      */ {0.50f, 0.10f, 0, 0, 6.0f, 0, 1.00f, 0, 4, 0, 0.3f},
    /* SURPRESA  */ {0.00f, 0.00f, 0, 0, 4.5f, 0, 1.08f, 0, 0, 0, 0.3f},
    /* FELIZ     */ {0.06f, 0.55f, 0, 0, 9.0f, 0, 1.00f, 0, 0, 0, 1.3f},
    /* CURIOSA   */ {0.04f, 0.00f, 0, 1, 9.0f, 0, 1.00f, -4, -1, 0, 0.6f},
    /* ENTEDIADA */ {0.40f, 0.00f, 0, 0, 6.5f, 0, 1.00f, 4, 3, 0, 0},
    /* CARINHOSA */ {0.05f, 0.38f, 0, 0, 10.0f, 1, 1.00f, 0, 0, 0, 1.2f},
    // Nos novos, evite pálpebra ou pupila que assente em meio pixel (0,55 * 30 = 16,5;
    // no pet, a pupila é 4 + (pu - 7) / 2):
    // com o rosto animado, o arredondamento faria a linha tremer.
    /* TRISTE    */ {0.42f, 0.00f, 0, 0, 8.2f, 1, 1.00f, 0, 4, 1, -1.0f},
    /* DESCONFIADA */ {0.56f, 0.46f, 0, 0, 5.6f, 0, 1.00f, 6, 0, 0, -0.3f},
    /* APAIXONADA */ {0.00f, 0.30f, 0, 0, 12.0f, 0, 1.04f, 0, 0, 0, 1.2f},
    /* TONTA     */ {0.16f, 0.00f, 0, 0, 14.0f, 0, 1.00f, 0, 0, 0, -0.2f},
    /* ASSUSTADA */ {0.00f, 0.00f, 0, 0, 3.0f, 0, 0.92f, 0, 0, 0, -0.6f},
    /* CONVENCIDA */ {0.30f, 0.30f, 0.35f, 0, 8.2f, 0, 1.00f, 5, -2, 0, 0.8f},
    /* FESTEIRA  */ {0.04f, 0.42f, 0, 0, 10.0f, 1, 1.00f, 0, 0, 0, 1.4f},
    /* RINDO     */ {0.10f, 0.74f, 0, 0, 9.0f, 0, 1.00f, 0, 0, 0, 1.4f},
    /* MARAVILHADA */ {0.00f, 0.12f, 0, 0, 16.0f, 0, 1.06f, 0, -1, 0, 1.0f},
    /* DESCOLADA */ {0.20f, 0.00f, 0, 0, 7.0f, 0, 1.00f, 3, 0, 0, 0.8f},
    /* CHOROSA   */ {0.24f, 0.20f, 0, 0, 10.0f, 1, 1.00f, 0, 1, 1, -1.2f},
    /* ENVERGONHADA */ {0.34f, 0.30f, 0, 0, 7.2f, 1, 0.94f, 6, 4, 0, 0.2f},
    /* DORMINDO  */ {1.00f, 1.00f, 0, 0, 6.0f, 0, 1.00f, 0, 4, 0, 0.3f},
};

// Rigidez (k) e amortecimento (zeta) de cada parâmetro: LT LB AN BRL PU GL RS LX LY TR BO RO.
const float kK[] = {220, 220, 200, 260, 260, 200, 220, 170, 170, 200, 220, 220};
const float kZ[] = {0.8f, 0.8f, 0.8f, 0.7f, 0.75f, 0.9f, 0.55f, 0.85f, 0.85f, 0.8f, 0.8f, 0.65f};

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

// Animações contínuas dos rostos. O ritmo é baixo de propósito: cada quadro
// ocupa o I2C por mais de 20 ms, e o loop espera.
const int kExtraMs = 100;    // passo da espiral, da lágrima, do suor e do tremor
const int kSonoMs = 250;     // passo dos "Z" da soneca
const int kEspiaMs = 1200;   // DESCONFIADA troca de lado
const int kGotaN = 16, kGotaCai = 12;  // ciclo da gota e quantos passos ela aparece
const int kSonoN = 12;       // passos de um "Z" até sumir
const float kRefLT = 0.24f, kRefLB = 0.18f;  // pálpebras de quem está pensando
const int kSonhoCx = 108, kSonhoCy = 18, kSonhoR = 17;  // balão do sonho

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
  t_[TR] = e.tr; t_[BO] = e.bo;
  // Placas do Wheatley: tortas ao acaso, mais ainda quando ele estranha algo.
  t_[RO] = !wheatley_ || expression_ == EyeExpression::DORMINDO ? 0.0f
           : expression_ == EyeExpression::CURIOSA     ? 0.9f
           : expression_ == EyeExpression::DESCONFIADA ? 0.6f * lado_
                                                       : rola_;
  if (expression_ == EyeExpression::DORMINDO) {  // olho fechado não passeia
    t_[LX] = e.bx; t_[LY] = e.by;
    abrirEspaco();
    return;
  }
  const float bx = expression_ == EyeExpression::DESCONFIADA ? e.bx * lado_ : e.bx;
  t_[LX] = clampf((float)lookX_, -10, 10) + bx + jitX_;
  t_[LY] = clampf((float)lookY_, -8, 8) + e.by + jitY_;
  if (reflete_) {
    if (t_[LT] < kRefLT) t_[LT] = kRefLT;
    if (t_[LB] < kRefLB) t_[LB] = kRefLB;
  }
  abrirEspaco();
}

void GladosEye::abrirEspaco() {
  if (!chapeu()) return;
  t_[RS] *= petMode_ ? 0.88f : wheatley_ ? 0.82f : 0.78f;
  if (!petMode_) t_[PU] *= 0.84f;
  t_[LX] *= 0.6f;
  t_[LY] = t_[LY] * 0.35f + (petMode_ ? 8.0f : wheatley_ ? 10.0f : 7.0f);
}

void GladosEye::enfeitar(Enfeite e, unsigned ms) {
  if (!ms) e = Enfeite::NENHUM;
  enfeiteAte_ = millis() + ms;
  if (e == enfeite_) return;
  enfeite_ = e;
  sujo_ = true;
  applyTargets();
  if (!iconActive() && expression_ != EyeExpression::DORMINDO) startBlink(1.0f, 110, 60, 200, millis());
}

bool GladosEye::enfeitePorNome(const char* nome, Enfeite& e) {
  static const char* const kNomes[] = {"nenhum", "festa", "natal", "bruxa", "coelho", "palha", "coracoes", "fogos"};
  for (int i = 0; i < 8; i++) if (!strcmp(nome, kNomes[i])) { e = (Enfeite)i; return true; }
  return false;
}

void GladosEye::setLook(int x, int y) {
  lookX_ = constrain(x, -10, 10);
  lookY_ = constrain(y, -8, 8);
  cabX_ = lookX_; cabY_ = lookY_;
  applyTargets();
}

void GladosEye::fitar(int x, int y, unsigned ms) {
  if (expression_ == EyeExpression::DORMINDO) return;
  reflete_ = false;
  nextWander_ = millis() + ms;
  x = constrain(x, -10, 10); y = constrain(y, -8, 8);
  if (x != lookX_ || y != lookY_) setLook(x, y);
  else { cabX_ = x; cabY_ = y; }
}

void GladosEye::refletir(unsigned ms) {
  const unsigned long agora = millis();
  if (!ms) {
    if (reflete_) { reflete_ = false; applyTargets(); }
    return;
  }
  if (expression_ == EyeExpression::DORMINDO) return;
  reflete_ = true; refleteAte_ = agora + ms;
  nextWander_ = refleteAte_;
  setLook((random(2) ? 1 : -1) * (int)random(6, 10), -(int)random(4, 7));
}

void GladosEye::atender(unsigned ms) {
  if (expression_ == EyeExpression::DORMINDO) return;
  reflete_ = false;
  nextWander_ = millis() + ms;
  setLook(0, -1);
  if (!bl_.active) startBlink(0.8f, 70, 15, 130, millis());
}

void GladosEye::bocejar() {
  if (expression_ != EyeExpression::DORMINDO && !iconActive()) startBlink(1.0f, 900, 1100, 1000, millis());
}

bool GladosEye::sonhar(const char* nome, const char* texto, unsigned ms) {
  const int id = icons::find(nome);
  if (id < 0 || expression_ != EyeExpression::DORMINDO) return false;
  sonho_ = id; sonhoT0_ = lastMs_; sonhoMs_ = ms;
  icons::sanitize(texto ? texto : "", sonhoTexto_, (int)sizeof sonhoTexto_);
  return true;
}

void GladosEye::notas(unsigned ms) {
  notas_ = ms > 0;
  notasAte_ = millis() + ms;
  sujo_ = true;
}

void GladosEye::pipoca(unsigned ms) {
  pipoca_ = ms > 0;
  pipocaAte_ = millis() + ms;
  sujo_ = true;
}

void GladosEye::getLook(int& x, int& y) const { x = lookX_; y = lookY_; }

void GladosEye::setExpression(EyeExpression e) {
  if (e == expression_) return;
  expression_ = e;
  applyTargets();
  const Forma f = e == EyeExpression::APAIXONADA ? CORACAO
                  : e == EyeExpression::TONTA    ? ESPIRAL
                  : e == EyeExpression::MARAVILHADA ? ESTRELA
                                                 : CIRCULO;
  pendingForma_ = f == forma_ ? -1 : f;  // no meio de outra troca, vale a última
  // Piscada curta e rasa: esconde o ponto mais "feio" do morph. Se a pupila muda
  // de forma, startBlink() fecha o olho todo.
  startBlink(0.7f, 100, pendingForma_ >= 0 ? 40 : 10, 200, millis());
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

void GladosEye::setProgresso(float fracao) {
  progresso_ = fracao >= 0.0f ? rnd(clampf(fracao, 0, 1) * kArcoN) : -1;
}

void GladosEye::setPetMode(bool pet) { setModo(pet ? EyeModo::PET : EyeModo::GLADOS); }

void GladosEye::setModo(EyeModo m) {
  const EyeModo agora = petMode_ ? EyeModo::PET : wheatley_ ? EyeModo::WHEATLEY : EyeModo::GLADOS;
  if (m == agora && pendingPet_ < 0) return;
  if (pendingPet_ == (int)m) return;
  pendingPet_ = (int)m;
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
  // Troca pendente (ícone, modo pet, pupila) só acontece com o olho bem fechado.
  if (pendingPet_ >= 0 || pendingIcon_ >= 0 || pendingForma_ >= 0) peak = 1.0f;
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

// Passo da animação contínua do rosto, na resolução em que é desenhada. Entra na
// assinatura de draw(): rosto sem animação não redesenha nada.
int GladosEye::quadroExtra() const {
  const int passo = (int)(lastMs_ / kExtraMs % 80);  // 80: múltiplo de todos os ciclos
  if (sonho_ >= 0) return (int)((lastMs_ - sonhoT0_) / kExtraMs);  // só dormindo
  if (expression_ == EyeExpression::DORMINDO) return (int)(lastMs_ / kSonoMs % kSonoN);
  if (forma_ == ESPIRAL) return passo % 10;
  if (expression_ == EyeExpression::ASSUSTADA || expression_ == EyeExpression::CHOROSA) return passo % kGotaN;
  if (expression_ == EyeExpression::RINDO) return passo % 4;
  if (expression_ == EyeExpression::TRISTE && p_[TR] > 0.6f) {
    const int g = passo % kGotaN;
    return g < kGotaCai ? g : kGotaCai;  // sem gota na tela: um quadro só
  }
  return -1;
}

int GladosEye::salto() const {
  static const int8_t kY[4] = {0, -2, -3, -1};
  return expression_ == EyeExpression::RINDO ? kY[(lastMs_ / kExtraMs) % 4] : 0;
}

int GladosEye::quadroEnfeite() const {
  const Enfeite e = enfeiteAgora();
  if (expression_ == EyeExpression::DORMINDO || (e != Enfeite::FESTA && e != Enfeite::NATAL && e != Enfeite::CORACOES && e != Enfeite::FOGOS)) return -1;
  // Fora da festa de verdade, 9 s a cada 45 s.
  if (expression_ != EyeExpression::FESTEIRA && lastMs_ / 1000 % 45 >= 9) return -1;
  return (int)(lastMs_ / kExtraMs % 100000);
}

int GladosEye::progressoVisivel() const {
  int cabeca, passos, grossura;
  arco(cabeca, passos, grossura);
  return passos || progresso_ < 0 ? 0 : progresso_;
}

void GladosEye::step(float dt, unsigned long now) {
  // Piscada: desce com seno, segura, sobe com seno (abre mais devagar).
  if (bl_.active) {
    const int32_t ms = desde(now, bl_.t0);
    float e = ms > 0 ? (float)ms : 0.0f;
    // Fechou: aplica as trocas pendentes. Vale mesmo se nenhum quadro cair
    // dentro do "hold", que é mais curto que um quadro nas piscadas de humor.
    if (e >= bl_.close) {
      if (pendingPet_ >= 0) {
        petMode_ = pendingPet_ == (int)EyeModo::PET;
        wheatley_ = pendingPet_ == (int)EyeModo::WHEATLEY;
        pendingPet_ = -1;
        applyTargets();
      }
      if (pendingForma_ >= 0) { forma_ = (Forma)pendingForma_; pendingForma_ = -1; }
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
  if (venceu(now, nextBlink_) && !bl_.active && !iconActive() &&
      expression_ != EyeExpression::DORMINDO) {
    blinkNow();
    if (doubleBlink_) { doubleBlink_ = false; nextBlink_ = now + random(2000, 5000); }
    else if (random(100) < (wheatley_ ? 40 : 15)) { doubleBlink_ = true; nextBlink_ = now + 260; }
    else nextBlink_ = now + (wheatley_ ? random(1200, 3200) : random(2000, 5000));
  }
  if (venceu(now, nextWander_)) {
    // Ouvindo, ela presta atenção: o olhar quase não passeia.
    const bool ouvindo = activity() == EyeActivity::OUVINDO;
    // Pensando, ela procura a resposta nos cantos de cima.
    const bool pensando = activity() == EyeActivity::PENSANDO;
    lookX_ = ouvindo ? random(-2, 3) : pensando ? (random(2) ? 1 : -1) * random(4, 10) : random(-10, 11);
    lookY_ = ouvindo ? random(-1, 2) : pensando ? -random(2, 8) : random(-6, 7);
    nextWander_ = now + random(1800, 5000);
    if (wheatley_) {  // inquieto: olha rápido para todo lado e entorta as placas
      if (!ouvindo) nextWander_ = now + random(450, 1900);
      rola_ = (random(201) - 100) / 100.0f;
    }
    if (!wheatley_ || random(3) == 0) { cabX_ = lookX_; cabY_ = lookY_; }
    applyTargets();
  }
  if (reflete_ && desde(now, refleteAte_) > 0) { reflete_ = false; applyTargets(); }
  if (sonho_ >= 0 && (expression_ != EyeExpression::DORMINDO || desde(now, sonhoT0_) > (int32_t)sonhoMs_)) { sonho_ = -1; sujo_ = true; }
  if (notas_ && desde(now, notasAte_) > 0) { notas_ = false; sujo_ = true; }
  if (pipoca_ && desde(now, pipocaAte_) > 0) { pipoca_ = false; sujo_ = true; }
  if (enfeite_ != Enfeite::NENHUM && desde(now, enfeiteAte_) > 0) enfeitar(Enfeite::NENHUM, 0);
  if (venceu(now, nextJit_)) {
    jitX_ = (random(3) - 1) * 0.7f;
    jitY_ = (random(3) - 1) * 0.5f;
    nextJit_ = now + random(300, 1000);
    applyTargets();
  }

  if (expression_ == EyeExpression::DESCONFIADA) {
    const int lado = now / kEspiaMs % 2 ? -1 : 1;
    if (lado != lado_) { lado_ = lado; applyTargets(); }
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
  if (emprestada_) return;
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
  uint32_t sig = petMode_ ? 1 : wheatley_ ? 2 : 0;
  auto junta = [&sig](int v) { sig = sig * 31 + (uint32_t)v; };
  int cabeca, passos, grossura;
  arco(cabeca, passos, grossura);
  junta(rnd(blink_ * 240.0f));
  junta(cabeca * 1024 + passos * 4 + grossura);
  junta(forma_); junta(quadroExtra()); junta(progressoVisivel());
  junta(rnd(p_[AN] * 960.0f)); junta(rnd(p_[TR] * 960.0f));
  junta(rnd(p_[LT] * 960.0f)); junta(rnd(p_[LB] * 960.0f));
  if (petMode_) {
    // O rosto entra já em pixels: a mola andando menos de 1 px não redesenha.
    int x, y, ml, ma;
    petRosto(x, y, ml, ma);
    junta(x); junta(y); junta(ml); junta(ma); junta(rnd(p_[BO] * 50.0f));
    junta(p_[BRL] > 0.25f);
    junta(rnd(pulsoFala() * 4.0f));
    junta(rnd((a_[OUV] + a_[PEN]) * 8.0f));
  } else {
    junta(rnd(p_[LX])); junta(rnd(p_[LY]));
    junta(rnd(28.0f * p_[RS])); junta(rnd(19.0f * p_[RS]));
    junta(pupila()); junta(p_[GL] > 0.5f);
    junta(rnd(p_[BRL] * 40.0f));
    if (wheatley_) {
      junta(rnd(clampf(p_[RO], -1.3f, 1.3f) * 60.0f)); junta(rnd(p_[LX] * 0.35f)); junta(rnd(p_[LY] * 0.7f)); junta(rnd(p_[LY] * 0.25f)); junta(rnd(22.0f * p_[RS]));
      junta(rnd(pulsoFala() * 2.0f)); junta(rnd(p_[PU] * 40.0f)); junta(rnd(a_[PEN] * 40.0f));
    }
  }
  junta((int)enfeiteAgora()); junta(quadroEnfeite());
  if (notas_ || pipoca_) junta(lastMs_ / 66);  // 15 quadros por segundo bastam
  if (!sujo_ && sig == lastSig_) return;
  lastSig_ = sig;
  sujo_ = false;
  display_->clearDisplay();
  if (quadroEnfeite() >= 0) renderEmVolta();
  if (petMode_) renderPet(); else if (wheatley_) renderWheatley(); else render();
  if (notas_) renderNotas();
  if (pipoca_) renderPipoca();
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
  // A boca segue o som. Se ele sai pelo PC, o robô não o ouve: abre e fecha sozinha por uns segundos.
  const float sozinha = t > 0.5f && t < 3.5f ? fabsf(sinf((t - 0.5f) * 6.0f)) : 0.0f;
  if (t < 0.05f) picoVoz_ = 0;
  if (nivel_ > picoVoz_) picoVoz_ = nivel_;
  icons::setVoz(isSpeaking() && picoVoz_ > 0.05f ? clampf((nivel_ / picoVoz_ - 0.52f) / 0.38f, 0.0f, 1.0f) : sozinha);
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

// Pupila preta: círculo com brilho, coração ou espiral girando.
void GladosEye::renderPupila(int x, int y, int r) {
  const uint16_t W = SSD1306_WHITE, B = SSD1306_BLACK;
  if (forma_ == CORACAO) {
    // Dois arcos em cima e um bico embaixo, coluna por coluna.
    const float m = r / 2.0f;
    for (int dx = -r; dx <= r; dx++) {
      const float a = fabsf((float)dx), c = m * m - (a - m) * (a - m);
      const int topo = rnd(-0.3f * r - (c > 0 ? sqrtf(c) : 0.0f));
      const int base = rnd(0.95f * r - 1.16f * a);
      if (base >= topo) display_->drawFastVLine(x + dx, y + topo, base - topo + 1, B);
    }
    if (r > 9) display_->fillCircle(x - rnd(m), y - rnd(0.4f * r), 2, W);  // no pet, só sujaria
    return;
  }
  if (forma_ == ESPIRAL) {
    const int n = r * 14;  // passos menores que 1 px na borda
    const float voltas = r > 9 ? 2.5f : 1.75f;
    const float giro = quadroExtra() * 0.1f;
    for (int i = 0; i <= n; i++) {
      const float q = (float)i / n, ang = (q * voltas - giro) * 2.0f * 3.14159265f;
      const int px = x + rnd(r * q * cosf(ang)), py = y + rnd(r * q * sinf(ang));
      display_->drawPixel(px, py, B);
      if (r > 9) { display_->drawPixel(px + 1, py, B); display_->drawPixel(px, py + 1, B); }
    }
    return;
  }
  if (forma_ == ESTRELA) {
    for (int dy = -r; dy <= r; dy++)
      for (int dx = -r; dx <= r; dx++) {
        const float q = sqrtf((float)(dx * dx + dy * dy));
        if (q > r) continue;
        // Distância até a ponta mais próxima, em pontas (0 na ponta, 0,5 no vale).
        float k = atan2f((float)dx, (float)-dy) * 5.0f / (2.0f * 3.14159265f);
        k = fabsf(k - floorf(k + 0.5f));
        // A borda é uma reta entre a ponta (raio r) e o vale (raio 0,42 r).
        const float a = k * 2.0f * 3.14159265f / 5.0f, vale = 0.42f * r, A = 3.14159265f / 5.0f;
        if (q * (r * sinf(a) + vale * sinf(A - a)) <= r * vale * sinf(A)) display_->drawPixel(x + dx, y + dy, B);
      }
    return;
  }
  display_->fillCircle(x, y, r, B);
}

// Gota de 3x5 com a ponta em (x, y): lágrima e suor.
void GladosEye::renderGota(int x, int y) {
  display_->drawFastVLine(x, y, 5, SSD1306_WHITE);
  display_->drawFastVLine(x - 1, y + 2, 2, SSD1306_WHITE);
  display_->drawFastVLine(x + 1, y + 2, 2, SSD1306_WHITE);
}

// Dois "Z" subindo na margem direita, maiores conforme sobem.
// O sonho: duas bolhas subindo do olho, o balão com a cena e a palavra embaixo.
void GladosEye::renderSonho() {
  const uint16_t W = SSD1306_WHITE, B = SSD1306_BLACK;
  const float t = (lastMs_ - sonhoT0_) / 1000.0f, fim = sonhoMs_ / 1000.0f;
  // Cresce em 0,6 s e encolhe no fim; o balão respira 1 px.
  const float u = clampf(t / 0.6f, 0, 1) * clampf((fim - t) / 0.5f, 0, 1);
  display_->fillCircle(80, 44, 1, W);
  if (u > 0.25f) display_->drawCircle(87, 37, 2, W);
  const int r = rnd(kSonhoR * u + sinf(t * 1.6f) * 0.6f * u);
  if (r < 4) return;
  display_->fillCircle(kSonhoCx, kSonhoCy, r, B);
  display_->drawCircle(kSonhoCx, kSonhoCy, r, W);
  if (u > 0.9f) {
    icons::draw(display_, sonho_, t, kSonhoCx, kSonhoCy, 0.42f);
    const int n = (int)((t - 0.8f) * 8.0f);
    if (n > 0 && sonhoTexto_[0]) icons::drawLabel(display_, sonhoTexto_, n, 88, 127, 46);
  }
}

// Quatro notas, duas por lado, subindo e balançando. Só nas margens: o rosto fica livre.
void GladosEye::renderNotas() {
  const uint16_t W = SSD1306_WHITE;
  // O Wheatley ocupa quase a tela toda: nele, só colcheias, coladas nas bordas.
  static const uint8_t kX[2][4] = {{7, 116, 19, 105}, {5, 117, 5, 117}};
  for (int i = 0; i < 4; i++) {
    const float sobe = (lastMs_ % 2800) / 2800.0f + i * 0.27f;
    const float u = sobe - floorf(sobe);
    const int x = kX[wheatley_][i] + rnd((wheatley_ ? 1.5f : 3.0f) * sinf(u * 12.6f + i)), y = 72 - rnd(u * 82.0f);
    display_->fillCircle(x, y, 2, W);
    display_->drawFastHLine(x - 3, y, 7, W);
    for (int k = 2; k < 4; k++) display_->drawFastVLine(x + k, y - 11, 11, W);
    if (i % 2 && !wheatley_) {  // par de colcheias, ligadas por cima
      display_->fillCircle(x - 8, y + 1, 2, W);
      for (int k = 0; k < 2; k++) display_->drawFastVLine(x - 6 + k, y - 10, 11, W);
      for (int k = 0; k < 3; k++) display_->drawFastHLine(x - 6, y - 12 + k, 10, W);
    } else {      // colcheia, com a bandeirola
      display_->drawLine(x + 4, y - 11, x + 7, y - 7, W);
      display_->drawLine(x + 4, y - 10, x + 7, y - 6, W);
      display_->drawFastVLine(x + 7, y - 6, 3, W);
    }
  }
}

// O balde listrado no canto direito e, a cada poucos segundos, uma pipoca que salta para o rosto.
void GladosEye::renderPipoca() {
  const uint16_t W = SSD1306_WHITE, B = SSD1306_BLACK;
  for (int y = 47; y < 64; y++) {  // mais largo em cima
    const int m = (y - 47) / 5, x0 = 105 + m, n = 21 - 2 * m;
    display_->drawFastHLine(x0 - 1, y, n + 2, B);
    display_->drawFastHLine(x0, y, n, W);
    for (int k = 1; k < 5; k += 2) display_->drawFastHLine(x0 + k * n / 5, y, n / 5, B);
  }
  display_->drawFastHLine(104, 46, 23, W);
  static const int8_t kX[5] = {107, 112, 116, 120, 124}, kY[5] = {43, 41, 43, 41, 43};
  for (int i = 0; i < 5; i++) {
    display_->fillCircle(kX[i], kY[i], 3, B);
    display_->drawCircle(kX[i], kY[i], 2, W);
    display_->drawPixel(kX[i], kY[i], W);
  }
  const float t = (lastMs_ % 3200) / 3200.0f;
  if (t < 0.3f) {
    const float u = t / 0.3f;
    display_->fillCircle(rnd(114 - 22 * u), rnd(38 - 80 * u * (1 - u) + 4 * u), 2, W);
  }
}

// ---------- enfeites ----------
static float semente(int i) { const float x = sinf(i * 12.9898f + 4.1f) * 43758.547f; return x - floorf(x); }

// O que cai (confete, neve) ou sobe (corações, fogos). O rosto é desenhado por cima.
void GladosEye::renderEmVolta() {
  const uint16_t W = SSD1306_WHITE;
  const Enfeite e = enfeiteAgora();
  const float t = quadroEnfeite() * 0.1f;
  if (e == Enfeite::FESTA || e == Enfeite::NATAL) {
    const bool neve = e == Enfeite::NATAL;
    for (int i = 0; i < 18; i++) {
      const float sobra = t / (neve ? 6.0f : 2.8f) * (0.8f + 0.4f * semente(i + 40)) + semente(i);
      const float u = sobra - floorf(sobra);
      const int x = 2 + (i * 53) % 120 + rnd(2.5f * sinf(t * 2.0f + i)), y = 1 + rnd(u * 62.0f);
      if (neve) {
        display_->drawPixel(x, y, W);
        if (i % 3 == 0) { display_->drawFastHLine(x - 1, y, 3, W); display_->drawFastVLine(x, y - 1, 3, W); }
      } else if (i % 3 == 0) { display_->drawFastHLine(x, y, 3, W); display_->drawFastHLine(x, y + 1, 3, W); }
      else if (i % 3 == 1) display_->drawFastVLine(x, y, 4, W);
      else display_->drawLine(x, y, x + 3, y + 2, W);
    }
  } else if (e == Enfeite::CORACOES) {
    static const uint8_t kCor[6] = {0x36, 0x7F, 0x7F, 0x3E, 0x1C, 0x08}, kX[6] = {8, 116, 20, 106, 3, 121};
    for (int i = 0; i < 6; i++) {
      const float sobra = t / 3.6f + i * 0.29f, u = sobra - floorf(sobra);
      const int x = kX[i] - 3 + rnd(2.0f * sinf(t * 2.2f + i)), y = 64 - rnd(u * 72.0f);
      for (int l = 0; l < 6; l++) for (int c = 0; c < 7; c++) if (y + l > 0 && kCor[l] >> c & 1) display_->drawPixel(x + c, y + l, W);
    }
  } else {
    static const uint8_t kX[4] = {16, 110, 18, 108}, kY[4] = {15, 13, 47, 46};
    for (int i = 0; i < 4; i++) {
      const float sobra = t / 1.8f + i * 0.37f, u = sobra - floorf(sobra);
      const float q = 2.0f + 12.0f * sqrtf(u);
      for (int k = 0; k < 10; k++) {
        const float a = k * 0.62832f + i, ca = cosf(a), sa = sinf(a);
        for (int j = 0; j < (u < 0.6f ? 3 : 1); j++) display_->drawPixel(kX[i] + rnd((q - j) * ca), kY[i] + rnd((q - j) * sa + 3.0f * u * u), W);
      }
    }
  }
}

// `base`: a linha onde o chapéu encosta na cabeça. Sobram uns 17 px para cima.
void GladosEye::renderChapeu(int cx, int base) {
  const uint16_t W = SSD1306_WHITE, B = SSD1306_BLACK;
  // Linha de um cone: recuo preto de 1 px, que solta o desenho do que está atrás.
  auto linha = [&](int x, int y, int m) { display_->drawFastHLine(x - m - 1, y, 2 * m + 3, B); display_->drawFastHLine(x - m, y, 2 * m + 1, W); };
  switch (enfeiteAgora()) {
    case Enfeite::FESTA:  // cone listrado, um pouco torto, com pompom
      for (int i = 0; i <= 15; i++) {
        const int m = i * 10 / 15, x = cx + (15 - i) / 4, y = base - 15 + i;
        linha(x, y, m);
        for (int dx = 1 - m; dx < m; dx++) if (((dx + 2 * i + 60) / 3) % 2) display_->drawPixel(x + dx, y, B);
      }
      display_->drawFastHLine(cx - 11, base, 23, W); display_->drawFastHLine(cx - 11, base + 1, 23, W);
      display_->fillCircle(cx + 4, base - 15, 3, B); display_->fillCircle(cx + 4, base - 15, 2, W);
      break;
    case Enfeite::NATAL:  // gorro caído para o lado
      for (int i = 0; i <= 11; i++) linha(cx + (11 - i) * (11 - i) / 9, base - 15 + i, 1 + i * 9 / 11);
      display_->fillCircle(cx + 15, base - 12, 4, B); display_->fillCircle(cx + 15, base - 12, 3, W);
      display_->fillRoundRect(cx - 14, base - 5, 29, 8, 3, B); display_->fillRoundRect(cx - 13, base - 4, 27, 6, 3, W);
      break;
    case Enfeite::BRUXA:  // ponta dobrada, fita com fivela, aba larga
      for (int i = 0; i <= 14; i++) linha(cx + (i < 5 ? (5 - i) : 0), base - 16 + i, i * 9 / 14);
      for (int k = 0; k < 2; k++) display_->drawFastHLine(cx - 8, base - 5 + k, 17, B);
      display_->drawFastHLine(cx - 2, base - 5, 4, W); display_->drawFastHLine(cx - 2, base - 4, 4, W);
      for (int k = 0; k < 3; k++) linha(cx, base - 1 + k, k == 1 ? 21 : 18);
      break;
    case Enfeite::COELHO:  // duas orelhas, com o miolo escuro
      for (int lado = -1; lado <= 1; lado += 2)
        for (int i = 0; i <= 16; i++) {
          const float h = (i - 8) / 8.5f, m = sqrtf(1.0f - h * h);
          const int x = cx + lado * (7 + (16 - i) / 5), y = base - 15 + i;
          linha(x, y, rnd(4.0f * m));
          if (i > 3 && i < 15) display_->drawFastHLine(x - 1, y, 3, B);
        }
      break;
    case Enfeite::PALHA:  // copa baixa, fita e aba desfiada
      for (int i = 0; i <= 8; i++) linha(cx, base - 10 + i, 7 + (i > 3 ? 3 : i));
      for (int k = 0; k < 2; k++) display_->drawFastHLine(cx - 9, base - 4 + k, 19, B);
      for (int k = 0; k < 3; k++) linha(cx, base - 1 + k, 20);
      for (int dx = -24; dx <= 24; dx += 3) if (abs(dx) > 18) display_->drawPixel(cx + dx, base + (dx & 1), W);
      for (int dx = -17; dx <= 17; dx += 4) display_->drawPixel(cx + dx, base, B);
      break;
    default: break;
  }
}

// Uma lente larga, com dois reflexos.
void GladosEye::renderOculos(int cx, int cy, int meia) {
  const uint16_t W = SSD1306_WHITE, B = SSD1306_BLACK;
  display_->fillRoundRect(cx - meia - 2, cy - 11, 2 * meia + 5, 22, 7, B);
  display_->fillRoundRect(cx - meia, cy - 9, 2 * meia + 1, 18, 6, W);
  for (int k = 0; k < 2; k++) display_->drawLine(cx - meia + 11 + k, cy - 6, cx - meia + 4 + k, cy + 4, B);
  display_->drawLine(cx - meia + 16, cy - 6, cx - meia + 9, cy + 4, B);
}

void GladosEye::renderBochecha(int cx, int y) {
  for (int k = -1; k <= 1; k++) display_->drawLine(cx + 4 * k + 1, y, cx + 4 * k - 1, y + 4, SSD1306_WHITE);
}

void GladosEye::renderZs() {
  for (int i = 0; i < 2; i++) {
    const int k = (quadroExtra() + i * kSonoN / 2) % kSonoN;
    const int lado = 4 + k / 4, x = 100 + k, y = 38 - 3 * k;
    display_->drawFastHLine(x, y, lado + 1, SSD1306_WHITE);
    display_->drawFastHLine(x, y + lado, lado + 1, SSD1306_WHITE);
    display_->drawLine(x, y + lado, x + lado, y, SSD1306_WHITE);
  }
}

void GladosEye::render() {
  const uint16_t W = SSD1306_WHITE, B = SSD1306_BLACK;
  const int extra = quadroExtra();
  const bool susto = expression_ == EyeExpression::ASSUSTADA;
  const int cx = 64 + rnd(p_[LX]) + (susto ? extra % 2 : 0);  // treme 1 px
  const int cy = 32 + rnd(p_[LY]) + salto();
  const int R = rnd(28.0f * p_[RS]);
  const int RI = rnd(19.0f * p_[RS]);
  const int pr = pupila();

  display_->drawCircle(cx, cy, R, W);
  display_->drawCircle(cx, cy, R - 1, W);
  display_->fillCircle(cx, cy, RI, W);
  renderPupila(cx, cy, pr);
  if (forma_ == CIRCULO) {
    display_->fillCircle(cx - 3, cy - 3, p_[GL] > 0.5f ? 3 : 2, W);
    if (p_[GL] > 0.5f) display_->fillCircle(cx + 6, cy + 5, 1, W);
  }

  const int vao = rnd((R - 1 + RI) / 2.0f);
  renderArco(cx, cy, vao);
  // Anel de foco: do topo, no sentido horário, encurta conforme o tempo passa.
  for (int i = 0, n = progressoVisivel(); i < n; i++) {
    const float ang = i * (2.0f * 3.14159265f / kArcoN) - 3.14159265f / 2.0f;
    display_->drawPixel(cx + rnd(vao * cosf(ang)), cy + rnd(vao * sinf(ang)), W);
  }

  // Sobrancelha (curiosa): linha solta acima do anel; some ao piscar.
  if (p_[BRL] > 0.25f && blink_ < 0.25f) {
    int off = rnd((1.0f - p_[BRL]) * 5.0f);
    display_->drawLine(cx - 16, cy - R - 1 + off, cx + 4, cy - R - 4 + off, W);
  }

  // Pálpebras: cortam o olho inteiro (anel e íris) e ganham uma borda branca.
  const float u = clampf(p_[LT] + blink_ * (1 - p_[LT]), 0, 1);
  const float l = clampf(p_[LB] + blink_ * (1 - p_[LB]), 0, 1);
  const float an = clampf(p_[AN], 0, 1), tr = clampf(p_[TR], 0, 1);
  // Fechado pelo humor (soneca), o traço curva para baixo, como quem dorme.
  const float sono = clampf((p_[LT] * p_[LB] - 0.8f) * 5.0f, 0, 1);
  const int R2 = R + 2;
  const float kb = 1.0f - blink_;
  if (u > 0.01f || l > 0.01f || an > 0.01f || tr > 0.01f) {
    for (int dx = -R2; dx <= R2; dx++) {
      const int x = cx + dx;
      const float t = clampf((float)dx / R, -1, 1);
      const float arc = 1 - t * t;
      float yT = cy - R2 + R2 * u + an * (14.5f + 0.28f * dx) * kb +
                 tr * (2.0f + 22.0f * t * t) * kb;
      float yB = cy + R2 - R2 * l - arc * p_[LB] * kb * 10.0f;
      if (yT > yB) { yT = yB = (yT + yB) / 2 + sono * arc * kb * 10.0f; }
      const int iT = rnd(yT), iB = rnd(yB);
      if (iT > cy - R2) display_->drawFastVLine(x, cy - R2, iT - (cy - R2), B);
      if (iB < cy + R2) display_->drawFastVLine(x, iB + 1, cy + R2 - iB, B);
      if ((u > 0.03f || an > 0.03f || tr > 0.03f) && dx * dx + (iT - cy) * (iT - cy) <= R * R) {
        display_->drawPixel(x, iT, W);
        if (an > 0.5f) display_->drawPixel(x, iT + 1, W);
      }
      if (l > 0.03f && dx * dx + (iB - cy) * (iB - cy) <= R * R) display_->drawPixel(x, iB, W);
    }
  }

  // Fora do olho, por cima de tudo.
  if (chapeu()) renderChapeu(cx, cy - R + 1);
  if (expression_ == EyeExpression::DESCOLADA) {
    renderOculos(cx, cy - 1, 23);
    for (int k = 0; k < 3; k++) display_->drawFastHLine(cx - 34, cy - 10 + k, 69, W);
  } else if (expression_ == EyeExpression::ENVERGONHADA) { renderBochecha(cx - R - 9, cy + 6); renderBochecha(cx + R + 9, cy + 6); }
  else if (expression_ == EyeExpression::CHOROSA)
    for (int j = 0; j < 3; j++) for (int lado = -1; lado <= 1; lado += 2) renderGota(cx + lado * (R + 5), cy - 6 + (extra * 2 + j * 11) % 32);
  if (expression_ == EyeExpression::DORMINDO) { if (sonho_ >= 0) renderSonho(); else renderZs(); }
  if (susto && extra < kGotaCai) renderGota(cx + R + 5, cy - 16 + extra);
  if (expression_ == EyeExpression::TRISTE && extra >= 0 && extra < kGotaCai)
    renderGota(cx + R - 2, cy + 13 + extra);
}

// Wheatley: um globo com íris de lâminas entre duas placas de metal. As placas são as
// pálpebras: nunca somem, entortam juntas (RO) e batem com a fala. O casco em volta
// anda menos que o olho, o que dá a impressão de esfera.
void GladosEye::renderWheatley() {
  const uint16_t W = SSD1306_WHITE, B = SSD1306_BLACK;
  const float grau = 3.14159265f / 180.0f;
  const int extra = quadroExtra();
  const bool susto = expression_ == EyeExpression::ASSUSTADA;
  const int treme = susto ? extra % 2 : 0;
  const int cx = 64 + rnd(p_[LX]) + treme, cy = 32 + rnd(p_[LY] * 0.7f) + salto();
  const float pulso = pulsoFala(), ro = rnd(clampf(p_[RO], -1.3f, 1.3f) * 60.0f) / 60.0f;  // em degraus, iguais aos da assinatura do quadro

  // Casco: dois arcos de cada lado, que rolam com as placas e abrem com a voz.
  const int bx = 64 + rnd(p_[LX] * 0.35f) + treme, by = 32 + rnd(p_[LY] * 0.25f);
  const int casco = 44 + rnd(pulso * 0.6f);
  // Dormindo ele some, e o "Z" ocupa a margem.
  for (int lado = expression_ == EyeExpression::DORMINDO ? 2 : 0; lado < 2; lado++) {
    for (int g = -43; g <= 43; g++) {
      const float a = (g + 180 * lado) * grau + ro * 0.10f, ca = cosf(a), sa = sinf(a);
      for (int k = 0; k < 3; k++) display_->drawPixel(bx + rnd((casco + k) * ca), by + rnd((casco + k) * sa), W);
      if (g > -26 && g < 26) display_->drawPixel(bx + rnd((casco - 5) * ca), by + rnd((casco - 5) * sa), W);
    }
  }

  // Globo, aro escuro, lâminas e pupila com um ponto de luz no centro.
  const int R = rnd(22.0f * p_[RS]);
  int pr = pupila();
  if (pr > R - 9) pr = R - 9;
  display_->fillCircle(cx, cy, R, W);
  display_->drawCircle(cx, cy, R - 4, B);
  if (forma_ == CIRCULO) {
    // Pensando, as lâminas giram. Oito iguais: basta a sobra de 1/8 de volta, que some com o PENSANDO.
    const float volta = (giro_ * 8.0f - floorf(giro_ * 8.0f)) * 45.0f * rnd(clampf(a_[PEN], 0, 1) * 40.0f) / 40.0f;
    for (int i = 0; i < 8; i++) {
      const float a = (i * 45.0f + 22.5f + volta) * grau, ca = cosf(a), sa = sinf(a);
      display_->drawLine(cx + rnd((pr + 2) * ca), cy + rnd((pr + 2) * sa), cx + rnd((R - 5) * ca), cy + rnd((R - 5) * sa), B);
    }
  }
  renderPupila(cx, cy, forma_ == CIRCULO ? pr : R - 7);
  if (forma_ == CIRCULO) display_->fillCircle(cx, cy, pr > 5 ? 2 : 1, W);

  // Placas. De olho arregalado, recuam.
  const int R2 = R + 6;
  const float folga = 0.30f - 0.20f * clampf((5.5f - p_[PU]) / 2.5f, 0, 1);
  const float bt = folga + (1 - folga) * clampf(p_[LT], 0, 1), bb = folga - 0.04f + (1.04f - folga) * clampf(p_[LB], 0, 1);
  const float u = clampf(bt + blink_ * (1 - bt), 0, 1), l = clampf(bb + blink_ * (1 - bb), 0, 1);
  const float an = clampf(p_[AN], 0, 1), tr = clampf(p_[TR], 0, 1), kb = 1.0f - blink_;
  const float sono = clampf((p_[LT] * p_[LB] - 0.8f) * 5.0f, 0, 1);
  for (int dx = -R2; dx <= R2; dx++) {
    const int x = cx + dx;
    const float t = (float)dx / R2, arc = 1 - t * t;
    const float torto = ro * dx * 0.20f * kb;
    float yT = cy - R2 + R2 * u + torto + an * (9.0f + 0.30f * dx) * kb + tr * (18.0f * t * t - 1.0f) * kb - pulso * 0.6f * kb;
    float yB = cy + R2 - R2 * l + torto - arc * p_[LB] * kb * 8.0f + pulso * 0.8f * kb;
    if (yT > yB) { yT = yB = (yT + yB) / 2 + sono * arc * 8.0f; }
    const int borda = rnd(sqrtf((float)(R2 * R2 - dx * dx)));
    const int iT = rnd(yT), iB = rnd(yB), y0 = cy - borda, y1 = cy + borda;
    if (iT > y0) {
      display_->drawFastVLine(x, y0, iT - y0, B);
      display_->drawPixel(x, y0, W); display_->drawPixel(x, iT, W); display_->drawPixel(x, iT - 1, W);
    }
    if (iB < y1) {
      display_->drawFastVLine(x, iB + 1, y1 - iB, B);
      display_->drawPixel(x, y1, W); display_->drawPixel(x, iB, W); display_->drawPixel(x, iB + 1, W);
    }
  }

  if (chapeu()) renderChapeu(cx, cy - R2 + 1);
  if (expression_ == EyeExpression::DESCOLADA) {
    renderOculos(cx, cy - 1, 21);
    for (int k = 0; k < 3; k++) display_->drawFastHLine(cx - 32, cy - 10 + k, 65, W);
  } else if (expression_ == EyeExpression::ENVERGONHADA) { renderBochecha(cx - R2 - 5, cy + 10); renderBochecha(cx + R2 + 5, cy + 10); }
  else if (expression_ == EyeExpression::CHOROSA)
    for (int j = 0; j < 3; j++) for (int lado = -1; lado <= 1; lado += 2) renderGota(cx + lado * (R2 + 3), cy - 6 + (extra * 2 + j * 11) % 32);
  // Ouvindo ou pensando, e o anel de foco: em volta das placas.
  renderArco(cx, cy, R2 + 3);
  for (int i = 0, n = progressoVisivel(); i < n; i++) {
    const float ang = i * (2.0f * 3.14159265f / kArcoN) - 3.14159265f / 2.0f;
    display_->drawPixel(cx + rnd((R2 + 3) * cosf(ang)), cy + rnd((R2 + 3) * sinf(ang)), W);
  }
  if (expression_ == EyeExpression::DORMINDO) { if (sonho_ >= 0) renderSonho(); else renderZs(); }
  if (susto && extra < kGotaCai) renderGota(117, 10 + extra);
  if (expression_ == EyeExpression::TRISTE && extra >= 0 && extra < kGotaCai) renderGota(cx + R - 2, cy + 13 + extra);
}

// Pensando, os olhinhos dão voltas; fora disso, seguem o olhar.
void GladosEye::petPupila(int& qx, int& qy) const {
  int cabeca, passos, grossura;
  arco(cabeca, passos, grossura);
  const float ang = cabeca * (2.0f * 3.14159265f / kArcoN) - 3.14159265f / 2.0f;
  const float volta = 4.0f * a_[PEN];
  qx = rnd(p_[LX] * 0.3f * (1.0f - a_[PEN]) + volta * cosf(ang));
  qy = rnd(p_[LY] * 0.3f * (1.0f - a_[PEN]) + volta * sinf(ang));
}

// Olhos cheios, de cantos redondos e sem pupila: quem olha é o rosto inteiro, que anda junto.
void GladosEye::petRosto(int& x, int& y, int& meiaL, int& meiaA) const {
  int qx, qy;
  petPupila(qx, qy);
  x = rnd(p_[LX] * 0.4f) + qx;
  y = rnd(p_[LY] * 0.4f) + qy + salto();
  // Ouvindo, os olhos crescem com o som; o susto encolhe e a surpresa arregala.
  meiaL = 11 + rnd((p_[RS] - 1.0f) * 20.0f);
  meiaA = 15 + rnd((p_[RS] - 1.0f) * 40.0f) + rnd(a_[OUV] * (0.5f + 1.5f * nivel_));
}

void GladosEye::renderPet() {
  const uint16_t W = SSD1306_WHITE, B = SSD1306_BLACK;
  const int extra = quadroExtra();
  const bool susto = expression_ == EyeExpression::ASSUSTADA;
  int ox, oy, ml, ma;
  petRosto(ox, oy, ml, ma);
  if (susto) ox += extra % 2;
  // As mesmas pálpebras do olho grande, em cada olhinho.
  const int rx = ml + 1, ry = ma + 1;
  const float u = clampf(p_[LT] + blink_ * (1 - p_[LT]), 0, 1);
  const float l = clampf(p_[LB] + blink_ * (1 - p_[LB]), 0, 1);
  const float an = clampf(p_[AN], 0, 1), tr = clampf(p_[TR], 0, 1), kb = 1.0f - blink_;
  const float sono = clampf((p_[LT] * p_[LB] - 0.8f) * 5.0f, 0, 1);
  const int olhos[2] = {37, 91}, alto = 29;
  for (int i = 0; i < 2; i++) {
    const int x0 = olhos[i] + ox, y0 = alto + oy;
    display_->fillRoundRect(x0 - ml, y0 - ma, 2 * ml + 1, 2 * ma + 1, 7, W);
    if (forma_ != CIRCULO) renderPupila(x0, y0, 8);  // coração e espiral ainda aparecem dentro do olho
    if (u > 0.01f || l > 0.01f || an > 0.01f || tr > 0.01f) {
      for (int dx = -rx; dx <= rx; dx++) {
        // dentro: -1 na ponta de fora, 1 na do lado do nariz. Os dois olhos são
        // espelhados: a raiva desce por dentro, a tristeza cai por fora.
        const float dentro = (i == 0 ? dx : -dx) / (float)rx;
        const float arc = 1 - dentro * dentro, fora = (1 - dentro) / 2;
        float yT = y0 - ry + ry * u + an * 6.0f * (1 + dentro) * kb + tr * (11.0f * fora * fora - 1) * kb;
        float yB = y0 + ry - ry * l - arc * p_[LB] * kb * 7.0f;
        if (yT > yB) { yT = yB = (yT + yB) / 2 + sono * arc * kb * 5.0f; }
        const int x = x0 + dx, iT = rnd(yT), iB = rnd(yB);
        if (iT > y0 - ry) display_->drawFastVLine(x, y0 - ry, iT - (y0 - ry), B);
        if (iB < y0 + ry) display_->drawFastVLine(x, iB + 1, y0 + ry - iB, B);
        if (u > 0.9f && dx > -rx && dx < rx) display_->drawFastVLine(x, iT - 1, 3, W);
      }
    }
  }
  // Sobrancelha da curiosa, só num olhinho.
  if (p_[BRL] > 0.25f && blink_ < 0.25f)
    for (int k = 0; k < 2; k++) display_->drawLine(olhos[1] + ox - 9, alto + oy - ma - 4 - k, olhos[1] + ox + 9, alto + oy - ma - 8 - k, W);
  if (expression_ == EyeExpression::DORMINDO) { if (sonho_ >= 0) renderSonho(); else renderZs(); }
  if (susto && extra < kGotaCai) renderGota(olhos[1] + ox + ml + 8, 12 + oy + extra);
  if (expression_ == EyeExpression::TRISTE && extra >= 0 && extra < kGotaCai)
    renderGota(olhos[1] + ox + 6, alto + oy + ma + 2 + extra);
  if (chapeu()) renderChapeu(64 + ox, alto + oy - ma);
  if (expression_ == EyeExpression::DESCOLADA) {
    const int y = alto + oy;
    for (int i = 0; i < 2; i++) {
      for (int k = y - ma; k <= y + ma; k++) display_->drawFastHLine(olhos[i] + ox - ml, k, 2 * ml + 1, B);
      renderOculos(olhos[i] + ox, y, 14);
    }
    for (int k = 0; k < 3; k++) display_->drawFastHLine(olhos[0] + ox - 20, y - 10 + k, olhos[1] - olhos[0] + 41, W);
  } else if (expression_ == EyeExpression::ENVERGONHADA) { renderBochecha(olhos[0] + ox - 6, alto + oy + ma + 4); renderBochecha(olhos[1] + ox + 6, alto + oy + ma + 4); }
  else if (expression_ == EyeExpression::CHOROSA)
    for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) renderGota(olhos[i] + ox + (i ? 5 : -5), alto + oy + ma + 1 + (extra * 2 + j * 8) % 16);
  // Boca grossa entre os olhos; abre com a fala e encolhe quando ela ouve ou pensa.
  // Arredondada a 1/50: a mola parando em 0,9999 não come um pixel do sorriso.
  const float bo = rnd(p_[BO] * 50.0f) / 50.0f, pulso = pulsoFala(), abre = pulso > 0 ? pulso : 0;
  const int largo = 8 - rnd(2.0f * clampf(a_[OUV] + a_[PEN], 0, 1));
  for (int dx = 0; dx <= largo; dx++) {
    const float arco = sqrtf(1.0f - (float)(dx * dx) / ((largo + 1) * (largo + 1)));
    const int y1 = 40 + oy + rnd(5.0f * bo * arco + (1 - bo) * 3), y2 = y1 + rnd(1.4f * abre * arco);
    // As duas metades saem da mesma conta: a boca nunca entorta.
    for (int lado = -1; lado <= 1; lado += 2) {
      display_->fillCircle(64 + ox + lado * dx, y1, 2, W);
      if (y2 > y1) { display_->drawFastVLine(64 + ox + lado * dx, y1, y2 - y1, W); display_->fillCircle(64 + ox + lado * dx, y2, 2, W); }
    }
  }
  // Anel de foco: aqui, uma linha na base que encurta.
  const int foco = rnd(progressoVisivel() * (float)OLED_WIDTH / kArcoN);
  if (foco > 0) display_->drawFastHLine(0, 63, foco, W);
}
