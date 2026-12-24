#pragma once
// emotions.h — sistema de emoções da GLaDOS.
// O humor tem valência (bom/ruim) e excitação (calma/agitada), decai
// com o tempo em direção a NEUTRA, e muda com o que acontece:
// elogio, insulto, sucesso, falha, ociosidade, interação.
#include <Arduino.h>
#include "eye.h"

enum class Emotion {
  NEUTRA,
  FELIZ,
  BRAVA,
  ENTEDIADA,
  CURIOSA,
  SONOLENTA,
  SURPRESA,
  CARINHOSA
};

enum class EmotionTrigger {
  ELOGIO,
  INSULTO,
  SUCESSO,
  FALHA,
  OCIO,
  INTERACAO,
  ACORDAR,
  DORMIR,
  NOVIDADE
};

class EmotionEngine {
 public:
  EmotionEngine();
  void setEmotion(Emotion e);
  Emotion current() const { return state_.current; }
  const char* name() const;
  const char* nameOf(Emotion e) const;
  float valence() const { return state_.valence; }  // -1 .. 1
  float arousal() const { return state_.arousal; }  // 0 .. 1
  void trigger(EmotionTrigger t);
  void tick(unsigned long now);  // decaimento: volta a NEUTRA com o tempo
  EyeExpression eyeExpression() const;
  // Quanto o olho deve "olhar" para cada emoção (desvio de olhar).
  void lookBias(int& x, int& y) const;

 private:
  struct State {
    Emotion current = Emotion::NEUTRA;
    float valence = 0.0f;
    float arousal = 0.3f;
    unsigned long lastChange = 0;
    unsigned long idleSince = 0;        // começo da contagem do tédio
  };
  State state_;
  void apply(Emotion e, float valence, float arousal);
  void mood(Emotion e);  // muda o humor sem contar como interação
};
