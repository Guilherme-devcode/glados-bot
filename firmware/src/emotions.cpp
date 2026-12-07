// emotions.cpp — humor que reage e depois esfria.
#include "emotions.h"

EmotionEngine::EmotionEngine() {}

void EmotionEngine::apply(Emotion e, float valence, float arousal) {
  state_.current = e;
  state_.valence = constrain(valence, -1.0f, 1.0f);
  state_.arousal = constrain(arousal, 0.0f, 1.0f);
  state_.lastChange = millis();
  state_.lastInteraction = millis();
}

void EmotionEngine::setEmotion(Emotion e) {
  switch (e) {
    case Emotion::FELIZ: apply(e, 0.8f, 0.7f); break;
    case Emotion::BRAVA: apply(e, -0.8f, 0.8f); break;
    case Emotion::ENTEDIADA: apply(e, -0.3f, 0.1f); break;
    case Emotion::CURIOSA: apply(e, 0.4f, 0.7f); break;
    case Emotion::SONOLENTA: apply(e, 0.0f, 0.1f); break;
    case Emotion::SURPRESA: apply(e, 0.3f, 0.9f); break;
    case Emotion::CARINHOSA: apply(e, 0.9f, 0.4f); break;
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
    default: return "neutra";
  }
}
const char* EmotionEngine::name() const { return nameOf(state_.current); }

void EmotionEngine::trigger(EmotionTrigger t) {
  state_.lastInteraction = millis();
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

void EmotionEngine::tick(unsigned long now) {
  // Sem interação por 5 min: tédio. Depois de 2 min no mesmo humor
  // forte, ele esfria em direção a NEUTRA.
  if (now - state_.lastInteraction > 5UL * 60UL * 1000UL &&
      state_.current != Emotion::ENTEDIADA &&
      state_.current != Emotion::SONOLENTA) {
    setEmotion(Emotion::ENTEDIADA);
    return;
  }
  if (now - state_.lastChange > 2UL * 60UL * 1000UL &&
      state_.current != Emotion::NEUTRA) {
    setEmotion(Emotion::NEUTRA);
  }
}

EyeExpression EmotionEngine::eyeExpression() const {
  switch (state_.current) {
    case Emotion::BRAVA: return EyeExpression::BRAVA;
    case Emotion::SONOLENTA: return EyeExpression::SONO;
    case Emotion::SURPRESA: return EyeExpression::SURPRESA;
    case Emotion::FELIZ: return EyeExpression::FELIZ;
    case Emotion::CARINHOSA: return EyeExpression::CARINHOSA;
    case Emotion::ENTEDIADA: return EyeExpression::ENTEDIADA;
    case Emotion::CURIOSA: return EyeExpression::CURIOSA;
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
    default: break;
  }
}
