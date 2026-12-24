// ponte_ui.cpp — eventos da ponte com o PC viram ícone, emoção e fala.
#include "app.h"

// ---------- ponte com o PC ----------
static void emocaoDeTexto(const String& e) {
  if (e == "FELIZ") emotions.setEmotion(Emotion::FELIZ);
  else if (e == "BRAVA") emotions.setEmotion(Emotion::BRAVA);
  else if (e == "ENTEDIADA") emotions.setEmotion(Emotion::ENTEDIADA);
  else if (e == "CURIOSA") emotions.setEmotion(Emotion::CURIOSA);
  else if (e == "SONOLENTA") emotions.setEmotion(Emotion::SONOLENTA);
  else if (e == "SURPRESA") emotions.setEmotion(Emotion::SURPRESA);
  else if (e == "CARINHOSA") emotions.setEmotion(Emotion::CARINHOSA);
}

static void tratarPonte(const PonteEvento& ev) {
  switch (ev.tipo) {
    case PonteEventoTipo::CONECTADA:
      Serial.println(String("Ponte conectada: ") + ev.texto + " acoes. Digite 'ponte acoes'.");
      if (!silencio() && !eye.isSpeaking()) mostrarIcone("wifi", "PONTE OK");
      break;
    case PonteEventoTipo::DESCONECTADA:
      Serial.println(F("Ponte desconectada. Tentando de novo a cada 5 s."));
      break;
    case PonteEventoTipo::ACEITA:
      mostrarIcone("engrenagem", "TAREFA");
      break;
    case PonteEventoTipo::PROGRESSO:
      if (!eye.iconActive()) { String f = ev.texto; f.toUpperCase(); mostrarIcone(ev.icone.c_str(), f); }
      break;
    case PonteEventoTipo::CONFIRMAR:
      emotions.trigger(EmotionTrigger::NOVIDADE);
      mostrarIcone("alerta", "SEGURE BOOT");
      Serial.println(String("[ponte] ") + ev.acao + (ev.repo.length() ? String(" em " + ev.repo) : String("")) + ": " + ev.texto);
      falar(ev.texto);
      falar(GLADOS_DIZ(G_PONTE_CONFIRMAR));
      break;
    case PonteEventoTipo::FIM:
      emotions.trigger(ev.sucesso ? EmotionTrigger::SUCESSO : EmotionTrigger::FALHA);
      emocaoDeTexto(ev.emocao);
      if (!mostrarIcone(ev.icone.c_str())) mostrarIcone(ev.sucesso ? "ok" : "erro");
      if (ev.texto.length()) falar(ev.texto);
      else falar(ev.sucesso ? GLADOS_DIZ(G_SUCESSO) : GLADOS_DIZ(G_FALHA));
      break;
    case PonteEventoTipo::ERRO:
      emotions.trigger(EmotionTrigger::FALHA);
      mostrarIcone("erro");
      falar(ev.texto.length() ? ev.texto : String(GLADOS_DIZ(G_PONTE_SEM_PONTE)));
      break;
  }
  eye.setExpression(emotions.eyeExpression());
}

void ponteUiTick(unsigned long agora) {
  ponte.tick(agora);
  PonteEvento ev;
  while (ponte.take(ev)) tratarPonte(ev);
}
