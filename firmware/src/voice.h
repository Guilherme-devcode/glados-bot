#pragma once
// voice.h — interface de voz da GLaDOS.
//
// HOJE: a interface real é o Serial (115200). Você digita como se
// estivesse falando, e ela responde no Serial. É assim que o modo
// GLaDOS já funciona, e é assim que o simulador em Python funciona.
//
// TODO — microfone I2S (não implementado, e não finja que está):
//   O kit usa o assistente Xiao Zhi, com microfone digital e
//   alto-falante próprios. Para voz de verdade, o caminho é:
//   1. Confirmar no manual do kit os pinos do microfone I2S
//      (geralmente INMP441: SCK/WS/SD) e do amplificador/ alto-falante
//      (geralmente MAX98357A: BCLK/LRC/DIN).
//   2. Capturar áudio I2S, enviar para um STT (ou usar o pipeline
//      do Xiao Zhi) e transformar em texto.
//   3. Passar o texto para GladosAssistant::responder() em main.cpp.
//   4. Transformar a resposta em áudio com um TTS e tocar no
//      alto-falante — ou, mais simples, usar a voz do próprio
//      Xiao Zhi com o prompt da GLaDOS.
//   Wake word sugerida: "ei GLaDOS" — hoje, basta digitar "ei glados"
//   no Serial que o main trata como acordar a assistente.
//
// TODO — Xiao Zhi:
//   O firmware original Xiao Zhi do kit não é substituído por este
//   repositório: este é um modo alternativo. Se quiser manter o
//   Xiao Zhi e só trocar a personalidade, o ponto de integração é o
//   prompt de sistema em personality.h (GLADOS_SYSTEM_PROMPT) —
//   injete-o no pipeline de diálogo do Xiao Zhi, em vez de
//   reescrever o pipeline de voz inteiro.
#include <Arduino.h>

static const char* WAKE_WORDS[] = {"ei glados", "glados", "ok glados"};
static const int NUM_WAKE_WORDS = 3;

inline bool isWakeWord(const String& s) {
  String t = s;
  t.toLowerCase();
  t.trim();
  for (int i = 0; i < NUM_WAKE_WORDS; i++)
    if (t == WAKE_WORDS[i] || t.startsWith(String(WAKE_WORDS[i]) + " "))
      return true;
  return false;
}
