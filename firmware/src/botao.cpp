// botao.cpp — BOOT (tapinha, duplo toque, troca de modo, confirmação da ponte),
// UP/DOWN (volume) e sensor de gestos.
// Quem distingue os toques é o toque.h (testado no PC); aqui só se decide o que fazer.
#include "app.h"
#include "audio.h"
#include "gesto.h"
#include "toque.h"
#include "voz_cliente.h"

static toque::Detector detector;
static SensorGesto sensorGesto;

static void tapinha() {
  if (memory.affinity() > 20) {
    emotions.trigger(EmotionTrigger::ELOGIO);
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
    Serial.println(F("Sensor de gestos PAJ7620 nao respondeu (SDA 41 / SCL 42). Sigo sem gestos."));
}

// Um passo ao apertar e outro a cada 300 ms segurando.
static void volumeTick(unsigned long agora) {
  static unsigned long proximo = 0;
  static bool antes = false;
  int passo = (digitalRead(BUTTON_UP_PIN) == LOW ? 10 : 0) - (digitalRead(BUTTON_DOWN_PIN) == LOW ? 10 : 0);
  if (!passo) {
    if (antes) proximo = agora + 30;  // contato instável ao soltar
    antes = false;
    return;
  }
  if ((long)(agora - proximo) < 0) return;
  antes = true;
  proximo = agora + 300;
  if (!audioSpkOk()) return;
  audioMudarVolume(passo);
  // Com um plano na tela, o aviso SEGURE BOOT não pode sumir.
  if (!ponte.aguardandoConfirmacao()) mostrarIcone("musica", String("VOL ") + audioVolume());
}

void botaoTick(unsigned long agora) {
  switch (detector.tick(digitalRead(BUTTON_PIN) == LOW, agora, ponte.aguardandoConfirmacao())) {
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
  switch (sensorGesto.tick(agora)) {
    case gesto::Acao::TROCAR_MODO: trocarModo(); break;
    case gesto::Acao::CONCORDAR: gimbal.gesture(GimbalGesture::CONCORDAR); break;
    case gesto::Acao::CURIOSA: gimbal.gesture(GimbalGesture::CURIOSA); break;
    case gesto::Acao::NADA: break;
  }
}
