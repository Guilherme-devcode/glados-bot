#pragma once
// voice.h — palavras de ativação digitadas no Serial.
//
// O Serial (115200) continua sendo a interface que sempre funciona: escreva como se
// falasse e ela responde. A voz de verdade está em:
//   audio.*         microfone e alto-falante I2S (desligados até confirmar os pinos)
//   voz_cliente.*   gatilho, detecção de fala e sessões assinadas com a ponte
//   docs/VOZ.md     pinos, uso, privacidade e limites
// Transcrição e voz sintética rodam no PC (glados-assistant), sem serviço pago.
//
// A palavra de ativação FALADA é reconhecida no PC, e só com VOZ_ESCUTA_CONTINUA = 1.
// Na placa não há detector (ideias em docs/VOZ.md). A lista abaixo vale para o texto.
#include <Arduino.h>

static const char* const WAKE_WORDS[] = {"ei glados", "glados", "ok glados", "oi glados"};
static const int NUM_WAKE_WORDS = sizeof(WAKE_WORDS) / sizeof(WAKE_WORDS[0]);

inline bool isWakeWord(const String& s) {
  String t = s;
  t.toLowerCase();
  t.trim();
  for (int i = 0; i < NUM_WAKE_WORDS; i++)
    if (t == WAKE_WORDS[i] || t.startsWith(String(WAKE_WORDS[i]) + " "))
      return true;
  return false;
}
