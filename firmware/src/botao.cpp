// botao.cpp — BOOT (tapinha, duplo toque, troca de modo, confirmação da ponte),
// UP/DOWN (volume) e sensor de gestos.
// Quem distingue os toques é o toque.h (testado no PC); aqui só se decide o que fazer.
#include "app.h"
#include "audio.h"
#include "despertador.h"
#include "gesto.h"
#include "jogos.h"
#include "portal.h"
#include "toque.h"
#include "voz_cliente.h"

static toque::Detector detector;
static SensorGesto sensorGesto;

static void tapinha() {
  if (emotions.dormindo()) {  // acordada no susto: sem bronca nem afinidade
    emotions.setEmotion(Emotion::ASSUSTADA);
    gimbal.gesture(GimbalGesture::PULO);
    falar(GLADOS_DIZ(G_ACORDOU_SUSTO));
    return;
  }
  if (memory.affinity() > 20) {
    reagirElogio();
    memory.recordInteraction(true);
    gimbal.gesture(GimbalGesture::CONCORDAR);
    mostrarIcone("coracao");
    falar(GLADOS_DIZ(G_TAPINHA_CARINHO));
  } else {
    emotions.trigger(EmotionTrigger::INSULTO);
    gimbal.gesture(GimbalGesture::TREMER);
    falar(GLADOS_DIZ(G_TAPINHA));
  }
}

void botaoBegin() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUTTON_UP_PIN, INPUT_PULLUP);
  pinMode(BUTTON_DOWN_PIN, INPUT_PULLUP);
  if (GESTURE_ENABLED && !sensorGesto.begin())
    Serial.println(F("Sensor de gestos PAJ7620 nao respondeu (SDA 41 / SCL 42). Tento de novo a cada 5 s."));
}

// Um passo ao apertar e outro a cada 300 ms segurando.
static void volumeTick(unsigned long agora) {
  static unsigned long proximo = 0;
  static bool antes = false;
  // UP e DOWN juntos por 3 s abrem a rede de configuração: funciona sem PC nenhum.
  // Um toque curto nos dois abre os jogos.
  static unsigned long juntosDesde = 0;
  static int volumeAntes = 0;
  if (digitalRead(BUTTON_UP_PIN) == LOW && digitalRead(BUTTON_DOWN_PIN) == LOW) {
    if (!juntosDesde) {
      juntosDesde = agora;
      if (antes) audioFixarVolume(volumeAntes);  // o primeiro dedo já tinha mexido no volume
    }
    else if (agora - juntosDesde > 3000 && !portalAberto()) portalAbrir();
    antes = true;
    proximo = agora + 600;  // soltar um antes do outro não mexe no volume
    return;
  }
  if (juntosDesde) {
    const unsigned long t = agora - juntosDesde;
    juntosDesde = 0;
    if (t > 40 && t < 1200 && !ponte.aguardandoConfirmacao()) { eye.clearIcons(); jogosAbrirLista(); return; }
  }
  int passo = (digitalRead(BUTTON_UP_PIN) == LOW ? 10 : 0) - (digitalRead(BUTTON_DOWN_PIN) == LOW ? 10 : 0);
  if (!passo) {
    if (antes) proximo = agora + 30;  // contato instável ao soltar
    antes = false;
    return;
  }
  if ((long)(agora - proximo) < 0) return;
  if (!antes) volumeAntes = audioVolume();
  antes = true;
  proximo = agora + 300;
  emotions.despertar();
  if (!audioSpkOk()) return;
  audioMudarVolume(passo);
  // Com um plano na tela, o aviso SEGURE BOOT não pode sumir.
  if (!ponte.aguardandoConfirmacao()) mostrarIcone("musica", String("VOL ") + audioVolume());
}

void botaoTick(unsigned long agora) {
  if (jogosBotoes(digitalRead(BUTTON_PIN) == LOW, digitalRead(BUTTON_UP_PIN) == LOW, digitalRead(BUTTON_DOWN_PIN) == LOW, agora)) {
    detector.tick(false, agora, false);
    return;  // na partida, mão perto do sensor também não troca de modo
  }
  toque::Ev ev = detector.tick(digitalRead(BUTTON_PIN) == LOW, agora, ponte.aguardandoConfirmacao());
  // Despertador tocando: qualquer toque só o faz calar.
  if (ev != toque::Ev::NADA && !ponte.aguardandoConfirmacao() && despertadorCalar()) ev = toque::Ev::NADA;
  switch (ev) {
    case toque::Ev::LONGO:
      if (ponte.aguardandoConfirmacao()) {
        // Única forma de aprovar uma tarefa que altera arquivos no PC.
        ponte.aprovar();
        mostrarIcone("ok", "APROVADO");
        falar(GLADOS_DIZ(G_PONTE_APROVADO));
      } else {
        trocarModo();
      }
      break;
    case toque::Ev::DUPLO:
      if (!vozOuvir()) tapinha();  // sem microfone, dois toques são só carinho repetido
      break;
    case toque::Ev::SIMPLES:
      tapinha();
      break;
    default: break;
  }

  volumeTick(agora);

  // Gesto nunca aprova tarefa da ponte: isso é só segurar o BOOT.
  gesto::Acao mao = sensorGesto.tick(agora);
  if (mao != gesto::Acao::NADA && despertadorCalar()) mao = gesto::Acao::NADA;
  if (mao != gesto::Acao::NADA) emotions.despertar();
  switch (mao) {
    case gesto::Acao::TROCAR_MODO: trocarModo(); break;
    case gesto::Acao::CONCORDAR: gimbal.gesture(GimbalGesture::CONCORDAR); break;
    case gesto::Acao::CURIOSA: gimbal.gesture(GimbalGesture::CURIOSA); break;
    case gesto::Acao::TONTA:
      emotions.setEmotion(Emotion::TONTA);
      falarSe(gladosLinhaPorEmocao("tonta"));
      break;
    case gesto::Acao::NADA: break;
  }
}
