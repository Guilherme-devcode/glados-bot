// botao.cpp — BOOT (tapinha, troca de modo, confirmação da ponte) e gesto.
#include "app.h"

static unsigned long botaoInicio = 0;
static bool botaoSegurando = false;
static bool botaoLongoFeito = false;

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
  // Botão BOOT: toque curto = tapinha; segurar 2 s = troca de modo
  if (digitalRead(BUTTON_PIN) == LOW) {
    if (!botaoSegurando) { botaoSegurando = true; botaoInicio = agora; botaoLongoFeito = false; }
    else if (!botaoLongoFeito && agora - botaoInicio > BUTTON_HOLD_MS) {
      botaoLongoFeito = true;
      if (ponte.aguardandoConfirmacao()) {
        // Única forma de aprovar uma tarefa que altera arquivos no PC.
        ponte.aprovar();
        mostrarIcone("ok", "APROVADO");
        falar(GLADOS_DIZ(G_PONTE_APROVADO));
      } else {
        trocarModo();
      }
      delay(500);
    }
  } else {
    // Com um plano esperando o botão, toque curto não vira tapinha (evita confusão).
    if (botaoSegurando && !botaoLongoFeito && !ponte.aguardandoConfirmacao() &&
        feat::classificarToque(agora - botaoInicio) == feat::TOQUE_TAPINHA) tapinha();
    botaoSegurando = false;
  }

  // Gesto (se ligado): aceno troca de modo
  if (GESTURE_PIN >= 0 && digitalRead(GESTURE_PIN) == HIGH) {
    trocarModo();
    delay(500);
  }
}
