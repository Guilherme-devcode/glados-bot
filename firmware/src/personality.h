#pragma once
// personality.h — a personalidade da GLaDOS, em pt-BR.
// Seleção de frases para o que o robô fala sozinho. A conversa livre é do
// Claude Code no PC, com a persona de ponte/persona/glados.md (glados-assistant).
//
// As frases ficam em data/personality.json e viram personality_data.h
// (gerado por tools/gen_personality.py). Nada aqui é copiado do roteiro
// de Portal: são frases escritas para este projeto, no mesmo tom —
// sarcástica, seca, passivo-agressiva, sempre útil de verdade, sem
// admitir que gosta de ajudar.
#include <Arduino.h>
#include <time.h>
#include <string.h>
#include "personality_data.h"

// ---------- prompt de sistema (reserva; a ponte usa a persona dela) ----------
// O texto do prompt e a orientação por humor vivem em data/personality.json.
#define GLADOS_SYSTEM_PROMPT G_PROMPT_SISTEMA

static const char* gladosOrientacaoHumor(const char* chave) {
  for (int i = 0; i < G_HUMOR_N; i++)
    if (!strcmp(G_HUMOR[i].nome, chave)) return G_HUMOR[i].texto;
  return G_HUMOR[0].texto;  // neutra
}

static String gladosBuildPrompt(const char* emocao, int afinidade) {
  String p(GLADOS_SYSTEM_PROMPT);
  p += "\n";
  p += gladosOrientacaoHumor(emocao);
  if (afinidade > 40) p += String(" ") + gladosOrientacaoHumor("afinidade_alta");
  else if (afinidade < -10) p += String(" ") + gladosOrientacaoHumor("afinidade_baixa");
  return p;
}

// ---------- seleção de frases ----------
// Sorteia uma frase do banco, sem repetir a anterior (qualquer banco).
// inline: a "última frase" é uma só para todos os .cpp.
inline const char* gladosPick(const char* const* bank, int n) {
  static const char* ultima = nullptr;
  if (n <= 0) return "";
  const char* r = bank[random(n)];
  for (int t = 0; n > 1 && r == ultima && t < 6; t++) r = bank[random(n)];
  ultima = r;
  return r;
}
#define GLADOS_DIZ(BANCO) gladosPick(BANCO, BANCO##_N)

// Frase de espera, enquanto a ponte trabalha. Com 1, 1 em cada 3 vezes quem
// fala é o tom "Wheatley" (tagarela e inseguro). Desligado por padrão, e só
// para espera: resultado de tarefa é sempre com ela.
#ifndef GLADOS_ESPERA_WHEATLEY
#define GLADOS_ESPERA_WHEATLEY 0
#endif
static inline const char* gladosEspera() {
#if GLADOS_ESPERA_WHEATLEY
  if (random(3) == 0) return GLADOS_DIZ(G_ESPERA_WHEATLEY);
#endif
  return GLADOS_DIZ(G_PONTE_PENSANDO);
}

// Substitui o primeiro "{}" do modelo pelo valor.
static String gladosFmt(const char* modelo, const String& valor) {
  String s(modelo);
  s.replace("{}", valor);
  return s;
}

static const char* gladosLinhaPorEmocao(const char* emocao) {
  for (int i = 0; i < G_EMOCOES_N; i++)
    if (!strcmp(G_EMOCOES[i].nome, emocao))
      return gladosPick(G_EMOCOES[i].linhas, G_EMOCOES[i].n);
  return GLADOS_DIZ(G_LINHAS);
}

// Saudação pelo horário (se o relógio já sincronizou com o NTP).
static const char* gladosSaudacao() {
  time_t t = time(nullptr);
  if (t > 1700000000L) {
    struct tm tmv;
    localtime_r(&t, &tmv);
    if (tmv.tm_hour >= 5 && tmv.tm_hour < 12) return GLADOS_DIZ(G_SAUDACOES_MANHA);
    if (tmv.tm_hour >= 12 && tmv.tm_hour < 18) return GLADOS_DIZ(G_SAUDACOES_TARDE);
    return GLADOS_DIZ(G_SAUDACOES_NOITE);
  }
  return GLADOS_DIZ(G_SAUDACOES);
}

// Reação de dev por palavra-chave (só usada no fallback offline, para
// não atropelar a ponte quando ela está conectada). nullptr = nada a dizer.
static const char* gladosReacaoDev(const String& baixa) {
  if (baixa.indexOf("bug") >= 0 || baixa.indexOf("erro") >= 0) return GLADOS_DIZ(G_DEV_BUG);
  if (baixa.indexOf("git") >= 0 || baixa.indexOf("commit") >= 0 ||
      baixa.indexOf("push") >= 0) return GLADOS_DIZ(G_DEV_GIT);
  if (baixa.indexOf("deploy") >= 0 || baixa.indexOf("producao") >= 0 ||
      baixa.indexOf("produção") >= 0) return GLADOS_DIZ(G_DEV_DEPLOY);
  if (baixa.indexOf("build") >= 0 || baixa.indexOf("compil") >= 0) return GLADOS_DIZ(G_DEV_BUILD);
  if (baixa.indexOf("cafe") >= 0 || baixa.indexOf("café") >= 0) return GLADOS_DIZ(G_DEV_CAFE);
  return nullptr;
}
