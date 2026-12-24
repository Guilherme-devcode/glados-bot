// fala.cpp — falar(): texto no Serial, olho pulsando enquanto ela fala.
#include "app.h"

// ---------- fala ----------
void gimbalTick(unsigned long agora) {
  static unsigned long proximo = 0;
  if (agora >= proximo) { gimbal.tick(); proximo = agora + 20; }
}

// Espera `ms` sem congelar o rosto: o olho e o gimbal continuam animando.
void animarPor(unsigned long ms) {
  unsigned long fim = millis() + ms;
  while (millis() < fim) {
    unsigned long agora = millis();
    eye.tick(agora);
    gimbalTick(agora);
    delay(2);
  }
}

void falar(const String& texto) {
  Serial.println(texto);
  eye.setExpression(emotions.eyeExpression());
  eye.setSpeaking(true);
  animarPor(1200);
  eye.setSpeaking(false);
}

// Frase solta: 2 em 3 vezes combina com o humor atual, senão uma genérica.
void falarAleatoria() {
  if (random(3) < 2) falar(gladosLinhaPorEmocao(emotions.name()));
  else falar(GLADOS_DIZ(G_LINHAS));
}
