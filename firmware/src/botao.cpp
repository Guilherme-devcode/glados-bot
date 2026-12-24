// botao.cpp — BOOT (tapinha, duplo toque, troca de modo, confirmação da ponte) e gesto.
// Quem distingue os toques é o toque.h (testado no PC); aqui só se decide o que fazer.
#include "app.h"
#include "toque.h"
#include "voz_cliente.h"

static toque::Detector detector;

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
  if (GESTURE_PIN >= 0) pinMode(GESTURE_PIN, INPUT);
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

  // Gesto (se ligado): aceno troca de modo; 2 s até valer outro.
  static unsigned long proximoGesto = 0;
  if (GESTURE_PIN >= 0 && agora >= proximoGesto && digitalRead(GESTURE_PIN) == HIGH) {
    proximoGesto = agora + 2000;
    trocarModo();
  }
}
