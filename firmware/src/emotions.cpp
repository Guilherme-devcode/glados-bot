// emotions.cpp — humor que reage e depois esfria.
#include "emotions.h"
#include <string.h>
#include <strings.h>

EmotionEngine::EmotionEngine() {}

void EmotionEngine::apply(Emotion e, float valence, float arousal) {
  state_.current = e;
  state_.valence = constrain(valence, -1.0f, 1.0f);
  state_.arousal = constrain(arousal, 0.0f, 1.0f);
  state_.lastChange = millis();
}

void EmotionEngine::setEmotion(Emotion e) {
  mood(e);
  state_.idleSince = acordadaDesde_ = state_.lastChange;
  dormindo_ = false;
}

void EmotionEngine::dormir() {
  mood(Emotion::SONOLENTA);
  dormindo_ = true;
}

void EmotionEngine::setFundo(Emotion e) {
  const bool descansando = state_.current == fundo_;
  fundo_ = e;
  if (descansando && !dormindo_) mood(e);
}

bool EmotionEngine::despertar() {
  if (dormindo_) { setEmotion(Emotion::CURIOSA); return true; }
  acordadaDesde_ = millis();
  return false;
}

void EmotionEngine::mood(Emotion e) {
  switch (e) {
    case Emotion::FELIZ: apply(e, 0.8f, 0.7f); break;
    case Emotion::BRAVA: apply(e, -0.8f, 0.8f); break;
    case Emotion::ENTEDIADA: apply(e, -0.3f, 0.1f); break;
    case Emotion::CURIOSA: apply(e, 0.4f, 0.7f); break;
    case Emotion::SONOLENTA: apply(e, 0.0f, 0.1f); break;
    case Emotion::SURPRESA: apply(e, 0.3f, 0.9f); break;
    case Emotion::CARINHOSA: apply(e, 0.9f, 0.4f); break;
    case Emotion::TRISTE: apply(e, -0.6f, 0.2f); break;
    case Emotion::DESCONFIADA: apply(e, -0.2f, 0.5f); break;
    case Emotion::APAIXONADA: apply(e, 1.0f, 0.6f); break;
    case Emotion::TONTA: apply(e, -0.1f, 0.6f); break;
    case Emotion::ASSUSTADA: apply(e, -0.5f, 1.0f); break;
    case Emotion::CONVENCIDA: apply(e, 0.6f, 0.5f); break;
    case Emotion::FESTEIRA: apply(e, 0.9f, 0.9f); break;
    case Emotion::RINDO: apply(e, 0.9f, 0.9f); break;
    case Emotion::MARAVILHADA: apply(e, 0.8f, 0.8f); break;
    case Emotion::DESCOLADA: apply(e, 0.6f, 0.4f); break;
    case Emotion::CHOROSA: apply(e, -0.8f, 0.5f); break;
    case Emotion::ENVERGONHADA: apply(e, 0.2f, 0.5f); break;
    default: apply(Emotion::NEUTRA, 0.0f, 0.3f); break;
  }
}

const char* EmotionEngine::nameOf(Emotion e) const {
  switch (e) {
    case Emotion::FELIZ: return "feliz";
    case Emotion::BRAVA: return "brava";
    case Emotion::ENTEDIADA: return "entediada";
    case Emotion::CURIOSA: return "curiosa";
    case Emotion::SONOLENTA: return "sonolenta";
    case Emotion::SURPRESA: return "surpresa";
    case Emotion::CARINHOSA: return "carinhosa";
    case Emotion::TRISTE: return "triste";
    case Emotion::DESCONFIADA: return "desconfiada";
    case Emotion::APAIXONADA: return "apaixonada";
    case Emotion::TONTA: return "tonta";
    case Emotion::ASSUSTADA: return "assustada";
    case Emotion::CONVENCIDA: return "convencida";
    case Emotion::FESTEIRA: return "festeira";
    case Emotion::RINDO: return "rindo";
    case Emotion::MARAVILHADA: return "maravilhada";
    case Emotion::DESCOLADA: return "descolada";
    case Emotion::CHOROSA: return "chorosa";
    case Emotion::ENVERGONHADA: return "envergonhada";
    default: return "neutra";
  }
}

bool EmotionEngine::porNome(const char* nome, Emotion& e) {
  if (!strcasecmp(nome, "sono")) { e = Emotion::SONOLENTA; return true; }
  const EmotionEngine nomes;
  for (int i = 0; i < kEmocoes; i++)
    if (!strcasecmp(nome, nomes.nameOf((Emotion)i))) { e = (Emotion)i; return true; }
  return false;
}
const char* EmotionEngine::name() const { return nameOf(state_.current); }

void EmotionEngine::trigger(EmotionTrigger t) {
  state_.idleSince = acordadaDesde_ = millis();
  dormindo_ = false;
  switch (t) {
    case EmotionTrigger::ELOGIO:
      // Ela gosta. Não vai admitir. O olho entrega.
      setEmotion(Emotion::CARINHOSA);
      break;
    case EmotionTrigger::INSULTO:
      setEmotion(Emotion::BRAVA);
      break;
    case EmotionTrigger::SUCESSO:
      setEmotion(Emotion::FELIZ);
      break;
    case EmotionTrigger::FALHA:
      setEmotion(Emotion::BRAVA);
      break;
    case EmotionTrigger::OCIO:
      setEmotion(Emotion::ENTEDIADA);
      break;
    case EmotionTrigger::INTERACAO:
      if (state_.current == Emotion::ENTEDIADA ||
          state_.current == Emotion::SONOLENTA)
        setEmotion(Emotion::CURIOSA);
      break;
    case EmotionTrigger::ACORDAR:
      setEmotion(Emotion::NEUTRA);
      break;
    case EmotionTrigger::DORMIR:
      setEmotion(Emotion::SONOLENTA);
      break;
    case EmotionTrigger::NOVIDADE:
      setEmotion(Emotion::SURPRESA);
      break;
  }
}

// Tempo com sinal: `now` é lido no começo do loop, e uma fala no mesmo loop
// marca o humor DEPOIS dele. Sem sinal, a conta dava a volta (~49 dias) e ela
// ficava entediada no instante em que alguém falava com ela.
static bool passou(unsigned long now, unsigned long desde, unsigned long ms) {
  return (int32_t)(now - desde) > (int32_t)ms;
}

void EmotionEngine::tick(unsigned long now) {
  if (dormindo_) return;
  if (passou(now, acordadaDesde_, 20UL * 60UL * 1000UL)) { dormir(); return; }
  const bool parada = state_.current == Emotion::ENTEDIADA ||
                      state_.current == Emotion::SONOLENTA;
  // Sem interação por 5 min: tédio. Esfriar não conta como interação.
  if (!parada && passou(now, state_.idleSince, 5UL * 60UL * 1000UL)) {
    mood(Emotion::ENTEDIADA);
    return;
  }
  // Susto, tontura e riso passam em 8 s.
  const bool breve = state_.current == Emotion::ASSUSTADA || state_.current == Emotion::TONTA || state_.current == Emotion::RINDO;
  const unsigned long dura = breve ? 8UL * 1000UL : 2UL * 60UL * 1000UL;
  // Depois de 2 min no mesmo humor, ele esfria em direção ao fundo. Se o que
  // passou foi o tédio (ou o sono), a contagem de 5 min recomeça daqui.
  if (state_.current != fundo_ && passou(now, state_.lastChange, dura)) {
    mood(fundo_);
    if (parada) state_.idleSince = state_.lastChange;
  }
}

EyeExpression EmotionEngine::eyeExpression() const {
  if (dormindo_) return EyeExpression::DORMINDO;
  switch (state_.current) {
    case Emotion::BRAVA: return EyeExpression::BRAVA;
    case Emotion::SONOLENTA: return EyeExpression::SONO;
    case Emotion::SURPRESA: return EyeExpression::SURPRESA;
    case Emotion::FELIZ: return EyeExpression::FELIZ;
    case Emotion::CARINHOSA: return EyeExpression::CARINHOSA;
    case Emotion::ENTEDIADA: return EyeExpression::ENTEDIADA;
    case Emotion::CURIOSA: return EyeExpression::CURIOSA;
    case Emotion::TRISTE: return EyeExpression::TRISTE;
    case Emotion::DESCONFIADA: return EyeExpression::DESCONFIADA;
    case Emotion::APAIXONADA: return EyeExpression::APAIXONADA;
    case Emotion::TONTA: return EyeExpression::TONTA;
    case Emotion::ASSUSTADA: return EyeExpression::ASSUSTADA;
    case Emotion::CONVENCIDA: return EyeExpression::CONVENCIDA;
    case Emotion::FESTEIRA: return EyeExpression::FESTEIRA;
    case Emotion::RINDO: return EyeExpression::RINDO;
    case Emotion::MARAVILHADA: return EyeExpression::MARAVILHADA;
    case Emotion::DESCOLADA: return EyeExpression::DESCOLADA;
    case Emotion::CHOROSA: return EyeExpression::CHOROSA;
    case Emotion::ENVERGONHADA: return EyeExpression::ENVERGONHADA;
    default: return EyeExpression::NORMAL;
  }
}

void EmotionEngine::lookBias(int& x, int& y) const {
  x = 0; y = 0;
  switch (state_.current) {
    case Emotion::BRAVA: y = -4; break;      // olhar de cima
    case Emotion::ENTEDIADA: y = 4; x = 6; break;  // olha para o lado
    case Emotion::CURIOSA: x = -6; break;
    case Emotion::SONOLENTA: y = 5; break;
    case Emotion::TRISTE: y = 5; break;
    case Emotion::ENVERGONHADA: x = 5; y = 5; break;
    case Emotion::CONVENCIDA: x = 4; y = -4; break;  // nariz em pé
    default: break;
  }
}
