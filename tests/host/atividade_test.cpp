// atividade_test.cpp — estados do olho (ouvindo, pensando, falando) e humor.
// Sem argumento: confere tudo. "quadros": imprime a sequência de referência
// que a prévia (simulator/faces_preview.html) tem que reproduzir.
#include "Arduino.h"
#include "Adafruit_SSD1306.h"
#define private public
#include "icons.cpp"
#include "eye.cpp"
#include "emotions.cpp"
#include <cstdio>
#include <cstring>

static int falhas = 0;
#define OK(c) do { if (!(c)) { printf("FALHOU linha %d: %s\n", __LINE__, #c); falhas++; } } while (0)

struct Banca {
  Adafruit_SSD1306 d;
  GladosEye eye{&d};
  float nivel = -2;  // -2: ninguém chama setAudioLevel
  int desenhos = 0;
  Banca() {
    memset(d.fb, 0, sizeof d.fb);
    eye.begin();
    eye.nextBlink_ = eye.nextWander_ = eye.nextJit_ = 0xFFFFFFFFUL;
  }
  void passo() {
    g_ms += 33;
    if (nivel > -2) eye.setAudioLevel(nivel);
    // "lixo" num pixel que nenhum rosto usa: some quando a tela é redesenhada.
    d.fb[127] = 1;
    eye.tick(g_ms);
    if (!d.fb[127]) desenhos++;
    d.fb[127] = 0;
  }
  void passos(int n) { while (n--) passo(); }
  int arcoN() { int c, n, g; eye.arco(c, n, g); return n; }
  int arcoC() { int c, n, g; eye.arco(c, n, g); return c; }
};

static void nivelMoveAPupila() {
  Banca b;
  const int normal = b.eye.pupila();
  b.eye.setActivity(EyeActivity::OUVINDO);
  b.nivel = 0; b.passos(25);
  const int quieto = b.eye.pupila();
  b.nivel = 0.5f; b.passos(25);
  const int meio = b.eye.pupila();
  b.nivel = 1.0f; b.passos(25);
  const int alto = b.eye.pupila();
  OK(quieto > normal && meio > quieto && alto > meio);
  OK(b.arcoN() == kArcoN);  // anel fechado
  b.nivel = 0; b.passos(1);
  OK(b.eye.nivel_ > 0.5f);  // soltura lenta: não despenca num quadro
  b.passos(30);
  OK(b.eye.pupila() == quieto);
  b.nivel = 1; b.passos(2);
  OK(b.eye.nivel_ > 0.7f);  // ataque rápido
  // Fora da faixa e pupila maior do humor: nunca come a íris toda.
  b.eye.setExpression(EyeExpression::CARINHOSA);
  b.nivel = 99; b.passos(40);
  OK(b.eye.nivel_ <= 1.0f && b.eye.pupila() == 16);
}

static void anelGira() {
  Banca b;
  b.eye.setActivity(EyeActivity::PENSANDO);
  b.passos(30);
  OK(b.arcoN() == kArcoPen);
  int voltas = 0, ant = b.arcoC();
  for (int i = 0; i < 61; i++) {  // ~2 s
    b.passo();
    const int c = b.arcoC(), dif = (c - ant + kArcoN) % kArcoN;
    OK(dif >= 3 && dif <= 6);  // sempre para o mesmo lado, passo parecido
    if (c < ant) voltas++;
    ant = c;
  }
  OK(voltas == 1 || voltas == 2);
}

// Troca de estado a cada poucos quadros (no meio das molas) com o som
// mudando: nem a pupila nem o arco podem pular.
static void semSalto() {
  Banca b;
  const EyeActivity seq[] = {EyeActivity::OUVINDO, EyeActivity::PENSANDO, EyeActivity::FALANDO,
                             EyeActivity::NENHUMA, EyeActivity::PENSANDO, EyeActivity::OUVINDO,
                             EyeActivity::FALANDO, EyeActivity::OUVINDO, EyeActivity::NENHUMA};
  b.nivel = 0.4f;
  int pr = b.eye.pupila(), n = b.arcoN();
  for (int espera : {2, 3, 5, 9, 20})
    for (EyeActivity a : seq) {
      b.eye.setActivity(a);
      OK(b.eye.pupila() == pr && b.arcoN() == n);  // trocar não muda nada na hora
      for (int i = 0; i < espera; i++) {
        b.passo();
        OK(abs(b.eye.pupila() - pr) <= 2);
        OK(abs(b.arcoN() - n) <= 28);  // de 0 a 180 em nunca menos de ~7 quadros
        pr = b.eye.pupila(); n = b.arcoN();
      }
    }
  b.eye.setActivity(EyeActivity::NENHUMA);
  b.passos(60);
  Banca limpo;
  limpo.passos(60);
  OK(!memcmp(b.d.fb, limpo.d.fb, sizeof b.d.fb));  // voltou ao normal, pixel a pixel
}

static void falaCompativel() {
  Banca b;
  OK(!b.eye.isSpeaking() && b.eye.activity() == EyeActivity::NENHUMA);
  // Sem ninguém alimentar o nível: pulso sintético de sempre.
  auto varia = [&b](int quadros) {
    int lo = 99, hi = 0;
    for (int i = 0; i < quadros; i++) { b.passo(); int p = b.eye.pupila(); lo = p < lo ? p : lo; hi = p > hi ? p : hi; }
    return hi - lo;
  };
  b.eye.setSpeaking(true);
  OK(b.eye.isSpeaking() && b.eye.activity() == EyeActivity::FALANDO);
  b.passos(20);
  OK(varia(20) >= 2);
  // audioNivel() devolvendo 0 porque não há áudio: continua pulsando.
  b.nivel = 0; b.passos(20);
  OK(varia(20) >= 2);
  // Veio som: segue o nível; nível 0 logo depois é pausa e a pupila descansa.
  b.nivel = 0.9f; b.passos(25);
  const int alto = b.eye.pupila();
  OK(varia(10) == 0 && alto >= 10);
  b.nivel = 0; b.passos(20);
  OK(b.eye.pupila() < alto && varia(10) == 0);
  // Pararam de alimentar (ou valor negativo): volta o sintético.
  b.nivel = -1; b.passos(20);
  OK(varia(20) >= 2);
  b.nivel = NAN; b.passos(3);
  OK(b.eye.nivel_ == b.eye.nivel_);
  b.eye.setSpeaking(false);
  OK(!b.eye.isSpeaking());
  // Fala curta no meio de PENSANDO devolve PENSANDO.
  b.nivel = -2;
  b.eye.setActivity(EyeActivity::PENSANDO);
  b.eye.setSpeaking(true);
  OK(b.eye.activity() == EyeActivity::FALANDO);
  b.eye.setSpeaking(false);
  OK(b.eye.activity() == EyeActivity::PENSANDO);
  // FALANDO por setActivity também termina com setSpeaking(false).
  b.eye.setActivity(EyeActivity::FALANDO);
  OK(b.eye.isSpeaking());
  b.eye.setSpeaking(false);
  OK(b.eye.activity() == EyeActivity::NENHUMA);
  // Duas falas coladas: a fase do pulso não volta a zero no meio.
  b.eye.setSpeaking(true); b.passos(13);
  int pr = b.eye.pupila();
  b.eye.setSpeaking(false); b.eye.setSpeaking(true);
  OK(b.eye.pupila() == pr);
}

static void naoRedesenhaAToa() {
  Banca b;
  b.passos(30); b.desenhos = 0;
  b.passos(60);
  OK(b.desenhos == 0);  // parada
  b.eye.setActivity(EyeActivity::OUVINDO);
  b.nivel = 0.5f; b.passos(60); b.desenhos = 0;
  b.nivel = 0.51f; b.passos(60);
  OK(b.desenhos <= 1);  // som quase constante
  b.eye.setActivity(EyeActivity::PENSANDO);
  b.passos(30); b.desenhos = 0;
  // Mesmo chamado a cada 2 ms, fica abaixo de ~30 quadros por segundo.
  for (int i = 0; i < 1000; i++) {
    g_ms += 2; b.d.fb[127] = 1; b.eye.tick(g_ms);
    if (!b.d.fb[127]) b.desenhos++;
  }
  OK(b.desenhos >= 50 && b.desenhos <= 61);
}

static void petEIcones() {
  Banca b;
  b.eye.setPetMode(true); b.passos(20);
  OK(b.eye.petMode());
  auto preto = [&b] { int n = 0; for (int y = 18; y < 43; y++) for (int x = 32; x < 57; x++) n += b.d.fb[y * 128 + x]; return n; };
  const int normal = preto();
  b.eye.setActivity(EyeActivity::OUVINDO); b.nivel = 1; b.passos(25);
  OK(preto() < normal);  // pupilas maiores, menos branco
  b.nivel = -2;
  b.eye.setActivity(EyeActivity::PENSANDO); b.passos(30);
  uint8_t antes[128 * 64]; memcpy(antes, b.d.fb, sizeof antes);
  b.passos(8);
  OK(memcmp(antes, b.d.fb, sizeof antes));  // os olhinhos rodam
  b.eye.setActivity(EyeActivity::NENHUMA);
  b.eye.setPetMode(false); b.passos(60);
  // Ícone tem prioridade: com ele na tela, pensar não muda nenhum pixel.
  Banca c, d;
  c.eye.setActivity(EyeActivity::PENSANDO); d.passos(0);
  c.eye.showIcon("ok", nullptr, 2000);
  const unsigned long t0 = g_ms;
  c.passos(30);
  g_ms = t0; d.eye.lastMs_ = t0; d.eye.showIcon("ok", nullptr, 2000); d.passos(30);
  OK(c.eye.icon_ >= 0 && !memcmp(c.d.fb, d.d.fb, sizeof c.d.fb));
}

// Defeitos antigos da piscada, achados na revisão.
static void piscadas() {
  // Ícone (ou pet) pedido e, logo em seguida, humor novo: a piscada curta do
  // humor tomava o lugar da outra e o ícone ficava preso.
  {
    Banca b;
    b.eye.showIcon("ok", nullptr, 3000);
    b.eye.setExpression(EyeExpression::FELIZ);
    b.passos(12);
    OK(b.eye.icon_ >= 0 && b.eye.pendingIcon_ < 0);
  }
  {
    Banca b;
    b.eye.setPetMode(true);
    b.eye.setExpression(EyeExpression::BRAVA);
    b.passos(12);
    OK(b.eye.petMode());
  }
  // Humor novo no meio de uma piscada: a pálpebra continua de onde estava.
  {
    Banca b;
    b.eye.blinkNow(); b.passos(3);
    const float antes = b.eye.blink_;
    OK(antes > 0.5f);
    b.eye.setExpression(EyeExpression::CURIOSA);
    b.passo();
    OK(fabsf(b.eye.blink_ - antes) < 0.35f);
  }
  // tick() com o relógio lido antes de uma fala (loop do main.cpp).
  {
    Banca b;
    const unsigned long velho = g_ms;
    b.passos(10);
    b.eye.showIcon("ok", nullptr, 3000);
    b.eye.tick(velho);
    OK(b.eye.bl_.active && b.eye.lastMs_ == g_ms);
    b.passos(10);
    OK(b.eye.icon_ >= 0);
  }
}

static void humor() {
  const unsigned long MIN = 60000UL;
  EmotionEngine e;
  // Humor marcado DEPOIS do `agora` do loop: não pode virar tédio.
  const unsigned long velho = g_ms;
  g_ms += 1500;
  e.trigger(EmotionTrigger::ELOGIO);
  e.tick(velho);
  OK(e.current() == Emotion::CARINHOSA);
  // Esfria em 2 min; tédio 5 min depois da última conversa (não do esfriar).
  const unsigned long t0 = g_ms;
  g_ms = t0 + 2 * MIN + 100; e.tick(g_ms);
  OK(e.current() == Emotion::NEUTRA);
  g_ms = t0 + 5 * MIN - 100; e.tick(g_ms);
  OK(e.current() == Emotion::NEUTRA);
  g_ms = t0 + 5 * MIN + 100; e.tick(g_ms);
  OK(e.current() == Emotion::ENTEDIADA);
  // O tédio também passa, e só volta depois de mais 5 min.
  g_ms += 2 * MIN + 100; e.tick(g_ms);
  OK(e.current() == Emotion::NEUTRA);
  g_ms += 5 * MIN - 100; e.tick(g_ms);
  OK(e.current() == Emotion::NEUTRA);
  g_ms += 200; e.tick(g_ms);
  OK(e.current() == Emotion::ENTEDIADA);
  e.trigger(EmotionTrigger::INTERACAO);
  OK(e.current() == Emotion::CURIOSA);
}

static void quadros() {
  Banca b;
  auto mostra = [&b](int n) {
    while (n--) { b.passo(); for (int i = 0; i < 128 * 64; i++) putchar(b.d.fb[i] ? '1' : '0'); putchar('\n'); }
  };
  auto rosto = [&] {
    b.eye.setActivity(EyeActivity::OUVINDO); b.nivel = 0; mostra(12);
    b.nivel = 0.8f; mostra(10); b.nivel = 0.2f; mostra(10);
    b.eye.setActivity(EyeActivity::PENSANDO); mostra(5);         // interrompe no meio
    b.eye.setActivity(EyeActivity::FALANDO); mostra(4);
    b.eye.setActivity(EyeActivity::PENSANDO); b.nivel = 0; mostra(30);
    b.eye.setExpression(EyeExpression::BRAVA); mostra(14);
    b.eye.setSpeaking(true); mostra(14);                         // sem som: sintético
    b.nivel = 0.7f; mostra(14); b.nivel = 0; mostra(10);
    b.eye.setSpeaking(false); b.eye.setActivity(EyeActivity::NENHUMA);
    b.eye.setExpression(EyeExpression::NORMAL); mostra(14);
  };
  rosto();
  b.eye.setPetMode(true); mostra(16);
  rosto();
}

int main(int argc, char** argv) {
  if (argc > 1 && !strcmp(argv[1], "quadros")) { quadros(); return 0; }
  nivelMoveAPupila(); anelGira(); semSalto(); falaCompativel();
  naoRedesenhaAToa(); petEIcones(); piscadas(); humor();
  if (falhas) { printf("%d falhas\n", falhas); return 1; }
  puts("atividade ok: ouvindo, pensando, falando, transicoes, piscadas e humor");
}
