#pragma once
// llm_client.h — cliente HTTP compatível com a API da OpenAI.
// POST /v1/chat/completions (ou o endpoint configurado em config.h).
// Sem chave configurada, configured() é false e ask() devolve "" —
// quem chama cai para o assistente offline. Nunca há chave fixada
// no código: ela vem de secrets.h.
#include <Arduino.h>

class LlmClient {
 public:
  bool configured() const;
  // Pergunta ao LLM com o prompt de sistema da GLaDOS.
  // `context` é um resumo curto da memória (fatos, nome, afinidade).
  // Devolve "" em qualquer falha (sem rede, timeout, HTTP != 200,
  // JSON inválido), para o chamador usar o offline.
  String ask(const String& userText, const String& systemPrompt,
             const String& context = "");
};
