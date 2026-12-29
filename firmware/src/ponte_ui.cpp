// ponte_ui.cpp — eventos da ponte com o PC viram ícone, emoção e fala.
#include "app.h"
#include "fala.h"

// ---------- ponte com o PC ----------
static bool trabalhando = false;
static String faseMostrada;

bool ponteTrabalhando() { return trabalhando; }

static void emocaoDeTexto(const String& e) {
  Emotion nova;
  if (EmotionEngine::porNome(e.c_str(), nova) && nova != Emotion::NEUTRA) emotions.setEmotion(nova);
}

static void tratarPonte(const PonteEvento& ev) {
  // Conectada não mexe: a ponte pode reconectar e seguir. Nos outros, só estes dois são trabalho.
  if (ev.tipo != PonteEventoTipo::CONECTADA)
    trabalhando = ev.tipo == PonteEventoTipo::ACEITA || ev.tipo == PonteEventoTipo::PROGRESSO;
  switch (ev.tipo) {
    case PonteEventoTipo::CONECTADA:
      Serial.println(String("Ponte conectada: ") + ev.texto + " acoes. Digite 'ponte acoes'.");
      if (!silencio() && !eye.isSpeaking()) mostrarIcone("wifi", "PONTE OK");
      break;
    case PonteEventoTipo::DESCONECTADA:
      Serial.println(F("Ponte desconectada. Tentando de novo a cada 5 s."));
      break;
    case PonteEventoTipo::ACEITA:
      faseMostrada = "";
      // Conversa vem sem ícone: o que se vê é ela pensando.
      if (ev.icone.length()) mostrarIcone("engrenagem", "TAREFA");
      break;
    case PonteEventoTipo::PROGRESSO:
      // Ícone só quando a fase muda; senão ele cobriria o olho pensando o tempo todo.
      if (ev.icone.length() && ev.texto != faseMostrada && !eye.iconActive()) {
        faseMostrada = ev.texto;
        String f = ev.texto; f.toUpperCase(); mostrarIcone(ev.icone.c_str(), f);
      }
      break;
    case PonteEventoTipo::CONFIRMAR:
      emotions.trigger(EmotionTrigger::NOVIDADE);
      mostrarIcone("alerta", ev.noApp ? "VEJA O APP" : "SEGURE BOOT");
      Serial.println(String("[ponte] ") + ev.acao + (ev.repo.length() ? String(" em " + ev.repo) : String("")) + ": " + ev.texto);
      // ALTA: passa na frente de qualquer conversa, porque o plano tem prazo.
      falarCom(ev.texto, fala::Prioridade::ALTA);
      falarCom(ev.noApp ? GLADOS_DIZ(G_PONTE_NO_APP) : GLADOS_DIZ(G_PONTE_CONFIRMAR), fala::Prioridade::ALTA);
      break;
    case PonteEventoTipo::FIM:
      emotions.trigger(ev.sucesso ? EmotionTrigger::SUCESSO : EmotionTrigger::FALHA);
      emocaoDeTexto(ev.emocao);
      // Ícone vazio: a ponte quer que o rosto apareça.
      // Imitação pedida: o bicho entra já, e aparece também no modo pet.
      if (ev.icone.startsWith("bicho_")) { eye.clearIcons(); if (!eye.showIcon(ev.icone.c_str())) mostrarIcone("ok"); }
      else if (!ev.icone.length()) eye.clearIcons();
      else if (!mostrarIcone(ev.icone.c_str())) mostrarIcone(ev.sucesso ? "ok" : "erro");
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

// LED da placa: âmbar piscando enquanto um plano espera o BOOT.
static void ledTick(unsigned long agora) {
  static bool aceso = true;  // apaga na primeira volta
  bool acender = ponte.aguardandoConfirmacao() && (agora / 500) % 2 == 0;
  if (acender == aceso) return;
  aceso = acender;
  neopixelWrite(RGB_LED_PIN, aceso ? RGB_LED_BRILHO : 0, aceso ? RGB_LED_BRILHO * 6 / 10 : 0, 0);
}

void ponteUiTick(unsigned long agora) {
  ponte.tick(agora);
  ledTick(agora);
  PonteEvento ev;
  while (ponte.take(ev)) tratarPonte(ev);
}
