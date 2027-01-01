#pragma once
// emotions.h — sistema de emoções da GLaDOS.
// O humor tem valência (bom/ruim) e excitação (calma/agitada), decai
// com o tempo em direção a NEUTRA, e muda com o que acontece:
// elogio, insulto, sucesso, falha, ociosidade, interação.
// Depois de 20 min sem ninguém por perto, ela dorme (soneca).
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
  CARINHOSA,
  TRISTE,
  DESCONFIADA,
  APAIXONADA,
  TONTA,
  ASSUSTADA,
  CONVENCIDA,
  FESTEIRA,
  RINDO,
  MARAVILHADA,
  DESCOLADA,
  CHOROSA,
  ENVERGONHADA
};
constexpr int kEmocoes = (int)Emotion::ENVERGONHADA + 1;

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
  // "Carinhosa", "SONO"... -> emoção, sem diferenciar maiúsculas. false se não
  // conhece (e não mexe em `e`).
  static bool porNome(const char* nome, Emotion& e);
  float valence() const { return state_.valence; }  // -1 .. 1
  float arousal() const { return state_.arousal; }  // 0 .. 1
  void trigger(EmotionTrigger t);
  void tick(unsigned long now);  // decaimento: volta a NEUTRA com o tempo
  // Soneca: SONOLENTA com a marca `dormindo`. Não esfria nem vira tédio; só
  // trigger(), setEmotion() ou despertar() acordam.
  bool dormindo() const { return dormindo_; }
  void dormir();
  // Alguém chegou perto (ou há algo em andamento): recomeça a contagem dos
  // 20 min. O humor só muda, para CURIOSA, se ela dormia; aí devolve true.
  bool despertar();
  // O humor de descanso: é para ele que ela esfria, em vez de NEUTRA. Quem manda é o app
  // (mágoa que dura, sono, tédio). Não conta como interação.
  void setFundo(Emotion e);
  Emotion fundo() const { return fundo_; }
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
  bool dormindo_ = false;
  Emotion fundo_ = Emotion::NEUTRA;
  unsigned long acordadaDesde_ = 0;  // contagem da soneca; o tédio não mexe nela
  void apply(Emotion e, float valence, float arousal);
  void mood(Emotion e);  // muda o humor sem contar como interação
};
