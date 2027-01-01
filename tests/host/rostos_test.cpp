// rostos_test.cpp — rostos novos, modo pet expressivo, soneca e anel de foco.
// Sem argumento: confere tudo. "mostra [nome]": desenha os rostos em texto.
// "quadros": sequência que a prévia (simulator/faces_preview.html) deve repetir.
#include "Arduino.h"
#include "Adafruit_SSD1306.h"
#define private public
#include "icons.cpp"
#include "eye.cpp"
#include "emotions.cpp"
#include "features_logic.h"
#include <cstdio>
#include <cstring>

static int falhas = 0;
#define OK(c) do { if (!(c)) { printf("FALHOU linha %d: %s\n", __LINE__, #c); falhas++; } } while (0)

static const int kRostos = (int)EyeExpression::DORMINDO + 1;
static const int kPrimeiroNovo = (int)EyeExpression::TRISTE;
static const char* const kNomes[] = {"NORMAL", "BRAVA", "SONO", "SURPRESA", "FELIZ", "CURIOSA", "ENTEDIADA", "CARINHOSA",
                                     "TRISTE", "DESCONFIADA", "APAIXONADA", "TONTA", "ASSUSTADA", "CONVENCIDA",
                                     "FESTEIRA", "RINDO", "MARAVILHADA", "DESCOLADA", "CHOROSA", "ENVERGONHADA", "DORMINDO"};
static_assert(sizeof(kNomes) / sizeof(*kNomes) == kRostos, "um nome por rosto");

struct Banca {
  Adafruit_SSD1306 d;
  GladosEye eye{&d};
  int desenhos = 0;
  explicit Banca(int pet = 0) {  // EyeModo: 0 GLaDOS, 1 pet, 2 Wheatley
    memset(d.fb, 0, sizeof d.fb);
    eye.begin();
    eye.nextBlink_ = eye.nextWander_ = eye.nextJit_ = 0xFFFFFFFFUL;
    if (pet) { eye.setModo((EyeModo)pet); passos(20); }
  }
  void passo() {
    g_ms += 33;
    d.fb[127] = 1;  // (127, 0) fica livre em todo rosto: some quando a tela é redesenhada
    eye.tick(g_ms);
    if (!d.fb[127]) desenhos++;
    OK(d.fb[127] == 0 || d.fb[127] == 1);
    d.fb[127] = 0;
  }
  void passos(int n) { while (n--) passo(); }
  // Assenta e para num instante fixo do ciclo das animações.
  void assenta(EyeExpression e) {
    eye.setExpression(e);
    passos(60);
    while (g_ms % 4800 > 33) passo();
    passos(12);
  }
};

// Sonho: só dormindo, cabe na tela, mostra o balão e devolve os "Z". Pensar e bocejar voltam ao normal.
static int difere(const uint8_t* a, const uint8_t* b);
static void sonhoPensarBocejo(bool mostra) {
  for (int modo = 0; modo < 3; modo++) {
    Banca b(modo);
    OK(!b.eye.sonhar("cafe", "BOLO"));
    b.assenta(EyeExpression::DORMINDO);
    static uint8_t antes[128 * 64]; memcpy(antes, b.d.fb, sizeof antes);
    OK(!b.eye.sonhar("naoexiste", ""));
    OK(b.eye.sonhar("cafe", "BOLO DE CENOURA GIGANTE"));
    b.passos(120);
    OK(difere(antes, b.d.fb) > 60);
    if (mostra) for (int y = 0; y < 64; y += 2) { for (int x = 0; x < 128; x++) { const int a = b.d.fb[y * 128 + x], c = b.d.fb[(y + 1) * 128 + x]; fputs(a && c ? "\u2588" : a ? "\u2580" : c ? "\u2584" : " ", stdout); } puts(""); }
    b.passos(200);
    OK(b.eye.sonho_ < 0);
    b.eye.setExpression(EyeExpression::NORMAL); b.passos(60);
    const float lt = b.eye.p_[GladosEye::LT];
    b.eye.refletir(1000); b.passos(25);
    OK(b.eye.p_[GladosEye::LT] > lt + 0.15f); OK(b.eye.p_[GladosEye::LY] < -2.0f);
    b.eye.nextWander_ = 0xFFFFFFFFUL; b.passos(60);
    OK(fabsf(b.eye.p_[GladosEye::LT] - lt) < 0.02f);
    b.eye.bocejar(); b.passos(45); OK(b.eye.blink_ > 0.95f); b.passos(70); OK(b.eye.blink_ < 0.05f);
  }
  EmotionEngine e; e.setFundo(Emotion::BRAVA); OK(e.current() == Emotion::BRAVA);
  e.setEmotion(Emotion::FELIZ); e.tick(g_ms + 130000); OK(e.current() == Emotion::BRAVA);
  e.setFundo(Emotion::NEUTRA); OK(e.current() == Emotion::NEUTRA);
  e.dormir(); e.setFundo(Emotion::BRAVA); OK(e.dormindo());
}

static int difere(const uint8_t* a, const uint8_t* b) {
  int n = 0;
  for (int i = 0; i < 128 * 64; i++) n += a[i] != b[i];
  return n;
}

static void rostosDistintos() {
  static uint8_t fb[kRostos][128 * 64];
  for (int pet = 0; pet < 3; pet++) {
    for (int i = 0; i < kRostos; i++) {
      Banca b(pet);
      b.assenta((EyeExpression)i);
      memcpy(fb[i], b.d.fb, sizeof b.d.fb);
    }
    for (int i = 0; i < kRostos; i++)
      for (int j = 0; j < i; j++) {
        const int n = difere(fb[i], fb[j]), minimo = i >= kPrimeiroNovo ? 60 : 1;
        if (n < minimo) { printf("FALHOU: %s e %s (pet %d) diferem em %d px\n", kNomes[i], kNomes[j], pet, n); falhas++; }
      }
  }
}

// Ir a um rosto novo e voltar deixa o NORMAL igual ao de fábrica, pixel a pixel.
static void voltaAoNormal() {
  for (int pet = 0; pet < 3; pet++) {
    Banca limpo(pet);
    limpo.passos(60);
    for (int i = 0; i < kRostos; i++) {
      Banca b(pet);
      b.assenta((EyeExpression)i);
      b.eye.setExpression(EyeExpression::NORMAL);
      b.passos(90);
      if (difere(b.d.fb, limpo.d.fb)) { printf("FALHOU: %s nao volta ao normal (pet %d)\n", kNomes[i], pet); falhas++; }
    }
  }
}

// Nenhum rosto gasta mais I2C do que o combinado (desenhos por segundo).
static void ritmo() {
  for (int pet = 0; pet < 3; pet++)
    for (int i = 0; i < kRostos; i++) {
      Banca b(pet);
      b.assenta((EyeExpression)i);
      b.desenhos = 0;
      const unsigned long t0 = g_ms;
      b.passos(364);  // ~12 s
      const float hz = b.desenhos * 1000.0f / (g_ms - t0);
      const EyeExpression e = (EyeExpression)i;
      const bool anima = e == EyeExpression::TRISTE || e == EyeExpression::DESCONFIADA || e == EyeExpression::TONTA ||
                         e == EyeExpression::ASSUSTADA || e == EyeExpression::DORMINDO ||
                         e == EyeExpression::FESTEIRA || e == EyeExpression::RINDO || e == EyeExpression::CHOROSA;
      const float max = !anima ? 0.0f : e == EyeExpression::DORMINDO ? 4.1f : 11.0f;
      if (hz > max || (anima && b.desenhos == 0)) {
        printf("FALHOU: %s (pet %d) faz %.1f desenhos/s\n", kNomes[i], pet, hz); falhas++;
      }
    }
}

// A pupila só muda de forma com o olho fechado, e vale o último humor pedido.
static void formaDaPupila() {
  Banca b;
  b.eye.setExpression(EyeExpression::APAIXONADA);
  while (b.eye.forma_ == GladosEye::CIRCULO && b.eye.bl_.active) b.passo();
  OK(b.eye.forma_ == GladosEye::CORACAO && b.eye.blink_ > 0.9f);
  b.passos(40);
  b.eye.setExpression(EyeExpression::TONTA); b.passo();
  b.eye.setExpression(EyeExpression::FELIZ); b.passos(40);
  OK(b.eye.forma_ == GladosEye::CIRCULO && b.eye.pendingForma_ < 0);
  b.eye.setExpression(EyeExpression::APAIXONADA); b.passo();
  b.eye.setExpression(EyeExpression::TONTA); b.passos(40);
  OK(b.eye.forma_ == GladosEye::ESPIRAL);
}

static void petBravaSimetrica() {
  Banca b(true);
  b.assenta(EyeExpression::BRAVA);
  // Os brilhos ficam à esquerda nas duas pupilas; o resto é espelho em x = 64.
  auto brilho = [](int x, int y) { return y >= 25 && y <= 29 && ((x >= 40 && x <= 44) || (x >= 80 && x <= 84)); };
  int tortos = 0;
  for (int y = 0; y < 64; y++)
    for (int x = 1; x < 64; x++)
      if (!brilho(x, y) && !brilho(128 - x, y)) tortos += b.d.fb[y * 128 + x] != b.d.fb[y * 128 + 128 - x];
  OK(tortos == 0);
  // O lado de dentro desce mais que o de fora.
  auto topo = [&b](int x) { int y = 0; while (y < 40 && !b.d.fb[y * 128 + x]) y++; return y; };
  OK(topo(50) > topo(38) && topo(78) > topo(90));
}

static void anelDeFoco() {
  for (int pet = 0; pet < 3; pet++) {
    Banca limpo(pet), b(pet);
    limpo.passos(30); b.passos(30);
    b.eye.setProgresso(-1); b.passos(3);
    OK(!difere(b.d.fb, limpo.d.fb));
    b.eye.setProgresso(1.0f); b.passo();
    const int cheio = difere(b.d.fb, limpo.d.fb);
    b.eye.setProgresso(0.5f); b.passo();
    const int meio = difere(b.d.fb, limpo.d.fb);
    OK(cheio > 100 && meio > cheio * 0.45f && meio < cheio * 0.55f);
    // Ouvindo e pensando, os arcos deles tomam o lugar.
    b.eye.setActivity(EyeActivity::PENSANDO); b.passos(30);
    OK(b.eye.progressoVisivel() == 0);
    b.eye.setActivity(EyeActivity::NENHUMA); b.passos(60);
    OK(difere(b.d.fb, limpo.d.fb) == meio);
    b.eye.setProgresso(NAN); b.passo();
    OK(!difere(b.d.fb, limpo.d.fb));
    // Um foco de 25 min inteiro: no máximo um desenho a cada 8 s.
    feat::Pomodoro p;
    const unsigned long t0 = g_ms;
    p.start(t0, 25, 5);
    b.eye.setProgresso(1); b.passo(); b.desenhos = 0;
    while (g_ms < t0 + 25 * 60000UL - 40) { b.eye.setProgresso(p.fracaoRestante(g_ms)); b.passo(); }
    OK(b.desenhos > 100 && b.desenhos <= 25 * 60 / 8);
  }
}

// Wheatley: o olho corre, a cabeça acompanha um olhar em cada três; dormindo, as placas param.
// Enfeites: cada um muda o rosto, cabe na tela com qualquer humor e olhar, some no prazo e devolve o rosto igual.
static void enfeites() {
  Enfeite x;
  OK(GladosEye::enfeitePorNome("natal", x) && x == Enfeite::NATAL); OK(!GladosEye::enfeitePorNome("peruca", x) && x == Enfeite::NATAL);
  for (int modo = 0; modo < 3; modo++) {
    Banca limpo(modo); limpo.assenta(EyeExpression::BRAVA); limpo.assenta(EyeExpression::NORMAL);
    static uint8_t fb[8][128 * 64];
    memcpy(fb[0], limpo.d.fb, sizeof fb[0]);
    for (int i = 1; i < 8; i++) {
      Banca b(modo);
      while (g_ms / 1000 % 45 != 0) b.passo();
      b.eye.enfeitar((Enfeite)i, 20000); b.passos(60);
      memcpy(fb[i], b.d.fb, sizeof fb[i]);
      for (int j = 0; j < i; j++) if (difere(fb[i], fb[j]) < 40) { printf("FALHOU: enfeite %d parece o %d (modo %d)\n", i, j, modo); falhas++; }
      // Nunca passa de 10 quadros por segundo, e com o que cai parado o desenho para.
      b.desenhos = 0; b.passos(120); OK(b.desenhos <= 42);
      while (g_ms / 1000 % 45 != 12) { if (g_ms % 9000 < 33) b.eye.enfeitar((Enfeite)i, 20000); b.passo(); }
      b.eye.enfeitar((Enfeite)i, 20000); b.passos(5); b.desenhos = 0; b.passos(120); OK(b.desenhos == 0);
      for (int k = 0; k < kRostos; k++) { b.eye.enfeitar((Enfeite)i, 20000); b.eye.setExpression((EyeExpression)k); b.eye.setLook(k % 2 ? 10 : -10, k % 3 ? 8 : -8); b.passos(30); }
      b.eye.setExpression(EyeExpression::NORMAL); b.eye.setLook(0, 0); b.passos(760);
      OK(b.eye.enfeite_ == Enfeite::NENHUM);
      if (difere(b.d.fb, fb[0])) { printf("FALHOU: sem o enfeite %d o rosto nao volta (modo %d)\n", i, modo); falhas++; }
    }
  }
}

static void wheatleyInquieto() {
  Banca b(2);
  g_sorte = 7; b.eye.nextWander_ = g_ms;
  int olhares = 0, cabecas = 0, x, y, cx, cy, ax = 99, acx = 99;
  for (int i = 0; i < 1800; i++) {  // um minuto
    b.passo();
    b.eye.getLook(x, y); b.eye.getCabeca(cx, cy);
    if (x != ax) olhares++;
    if (cx != acx) cabecas++;
    ax = x; acx = cx;
  }
  g_sorte = 0; b.eye.nextWander_ = b.eye.nextJit_ = b.eye.nextBlink_ = 0xFFFFFFFFUL;
  OK(olhares > 25);
  OK(cabecas > 3 && cabecas < olhares * 2 / 3);
  b.assenta(EyeExpression::DORMINDO);
  OK(fabsf(b.eye.p_[GladosEye::RO]) < 0.05f);
  b.eye.setLook(5, 5); b.eye.getCabeca(cx, cy); OK(cx == 5 && cy == 5);
  b.eye.setModo(EyeModo::GLADOS); b.passos(20); OK(!b.eye.wheatley() && !b.eye.petMode());
}

static void nomes() {
  EmotionEngine m;
  Emotion e;
  for (int i = 0; i < kEmocoes; i++) OK(EmotionEngine::porNome(m.nameOf((Emotion)i), e) && e == (Emotion)i);
  OK(EmotionEngine::porNome("CARINHOSA", e) && e == Emotion::CARINHOSA);
  OK(EmotionEngine::porNome("Sono", e) && e == Emotion::SONOLENTA);
  e = Emotion::FELIZ;
  OK(!EmotionEngine::porNome("banana", e) && !EmotionEngine::porNome("", e) && e == Emotion::FELIZ);
}

static const unsigned long MIN = 60000UL;
static EmotionEngine adormecida() {
  EmotionEngine e;
  e.trigger(EmotionTrigger::ACORDAR);
  const unsigned long t0 = g_ms;
  while (g_ms < t0 + 20 * MIN - 1000) { g_ms += 500; e.tick(g_ms); OK(!e.dormindo()); }
  while (g_ms < t0 + 20 * MIN + 1000) { g_ms += 500; e.tick(g_ms); }
  OK(e.dormindo() && e.current() == Emotion::SONOLENTA && e.eyeExpression() == EyeExpression::DORMINDO);
  return e;
}

static void soneca() {
  {
    EmotionEngine e = adormecida();
    for (int i = 0; i < 40 * 60; i++) { g_ms += 1000; e.tick(g_ms); }  // até os 60 min
    OK(e.dormindo() && e.current() == Emotion::SONOLENTA);
    OK(feat::brilhoAlvo(80, e.dormindo(), false) == 10);
    OK(e.despertar() && !e.dormindo() && e.current() == Emotion::CURIOSA);
    OK(feat::brilhoAlvo(80, e.dormindo(), false) == 80);
    g_ms += 1000; e.tick(g_ms);
    OK(!e.dormindo() && e.current() == Emotion::CURIOSA);  // a contagem recomeçou
  }
  const EmotionTrigger todos[] = {EmotionTrigger::ELOGIO, EmotionTrigger::INSULTO, EmotionTrigger::SUCESSO,
                                  EmotionTrigger::FALHA, EmotionTrigger::OCIO, EmotionTrigger::INTERACAO,
                                  EmotionTrigger::ACORDAR, EmotionTrigger::DORMIR, EmotionTrigger::NOVIDADE};
  for (EmotionTrigger t : todos) { EmotionEngine e = adormecida(); e.trigger(t); OK(!e.dormindo()); }
  { EmotionEngine e = adormecida(); e.trigger(EmotionTrigger::INTERACAO); OK(e.current() == Emotion::CURIOSA); }
  { EmotionEngine e = adormecida(); e.setEmotion(Emotion::ASSUSTADA); OK(!e.dormindo()); }
  // Acordada, despertar() só adia a soneca: não mexe no humor nem no tédio.
  {
    EmotionEngine e;
    e.trigger(EmotionTrigger::ACORDAR);
    const unsigned long t0 = g_ms;
    bool tedio = false;
    while (g_ms < t0 + 60 * MIN) {
      g_ms += 500; OK(!e.despertar()); e.tick(g_ms);
      tedio = tedio || e.current() == Emotion::ENTEDIADA;
    }
    OK(!e.dormindo() && tedio);
  }
  // Susto e tontura passam em 8 s; os outros humores novos, em 2 min.
  for (int i = (int)Emotion::TRISTE; i < kEmocoes; i++) {
    EmotionEngine e;
    e.setEmotion((Emotion)i);
    const bool breve = (Emotion)i == Emotion::TONTA || (Emotion)i == Emotion::ASSUSTADA || (Emotion)i == Emotion::RINDO;
    const unsigned long dura = breve ? 8000 : 2 * MIN;
    g_ms += dura - 100; e.tick(g_ms);
    OK(e.current() == (Emotion)i);
    g_ms += 200; e.tick(g_ms);
    OK(e.current() == Emotion::NEUTRA);
  }
  // Dormindo, o olho não pisca nem passeia, mesmo com o automático ligado.
  Banca b;
  b.eye.setExpression(EyeExpression::DORMINDO); b.passos(60);
  b.eye.nextBlink_ = b.eye.nextWander_ = b.eye.nextJit_ = g_ms;
  b.desenhos = 0;
  for (int i = 0; i < 300; i++) { b.passo(); OK(!b.eye.bl_.active); }
  OK(b.desenhos <= 42);
}

static void imprime(const Adafruit_SSD1306& d) {
  for (int y = 0; y < 64; y += 2) {
    for (int x = 0; x < 128; x++) {
      const int a = d.fb[y * 128 + x], c = d.fb[(y + 1) * 128 + x];
      fputs(a ? (c ? "█" : "▀") : (c ? "▄" : " "), stdout);
    }
    putchar('\n');
  }
}

static void quadros() {
  Banca b;
  auto mostra = [&b](int n) {
    while (n--) { b.passo(); for (int i = 0; i < 128 * 64; i++) putchar(b.d.fb[i] ? '1' : '0'); putchar('\n'); }
  };
  for (int pet = 0; pet < 2; pet++) {
    if (pet) { b.eye.setPetMode(true); mostra(16); }
    for (int i = 0; i < kRostos; i++) { b.eye.setExpression((EyeExpression)i); mostra(45); }
    b.eye.setExpression(EyeExpression::NORMAL); b.eye.setProgresso(0.7f); mostra(20); b.eye.setProgresso(-1);
  }
}

int main(int argc, char** argv) {
  if (argc > 1 && !strcmp(argv[1], "quadros")) { quadros(); return 0; }
  if (argc > 1 && !strcmp(argv[1], "mostra")) {
    for (int i = 0; i < kRostos; i++)
      for (int pet = 0; pet < 2; pet++) {
        if (argc > 2 && strcmp(argv[2], kNomes[i])) continue;
        Banca b(pet); b.assenta((EyeExpression)i);
        printf("--- %s%s\n", kNomes[i], pet ? " (pet)" : ""); imprime(b.d);
      }
    return 0;
  }
  rostosDistintos(); voltaAoNormal(); ritmo(); formaDaPupila(); petBravaSimetrica(); anelDeFoco(); nomes(); soneca(); enfeites(); wheatleyInquieto(); sonhoPensarBocejo(argc > 1);
  if (falhas) { printf("%d falhas\n", falhas); return 1; }
  puts("rostos ok: distintos, ritmo, pupila, pet, wheatley, anel de foco e soneca");
}
