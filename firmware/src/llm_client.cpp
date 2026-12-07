// llm_client.cpp
#include "llm_client.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"

bool LlmClient::configured() const {
  return strlen(LLM_API_KEY) > 0 && WiFi.status() == WL_CONNECTED;
}

String LlmClient::ask(const String& userText, const String& systemPrompt,
                      const String& context) {
  if (!configured()) return "";

  String system = systemPrompt;
  if (context.length() > 0) {
    system += "\nContexto sobre o usuário (use quando for relevante, "
              "sem revelar que é um resumo): ";
    system += context;
  }

  JsonDocument req;
  req["model"] = LLM_MODEL;
  req["max_tokens"] = LLM_MAX_TOKENS;
  req["temperature"] = 0.8;
  JsonArray messages = req["messages"].to<JsonArray>();
  JsonObject sys = messages.add<JsonObject>();
  sys["role"] = "system";
  sys["content"] = system;
  JsonObject usr = messages.add<JsonObject>();
  usr["role"] = "user";
  usr["content"] = userText;
  String body;
  serializeJson(req, body);

  WiFiClientSecure client;
  client.setInsecure();  // sem verificação de certificado: simples e
                         // adequado a um robô de mesa; use um CA
                         // próprio se preferir validar o servidor.
  HTTPClient http;
  http.setTimeout(LLM_TIMEOUT_MS);
  if (!http.begin(client, LLM_ENDPOINT)) return "";
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", String("Bearer ") + LLM_API_KEY);
  int code = http.POST(body);
  if (code != 200) {
    http.end();
    return "";
  }
  String payload = http.getString();
  http.end();

  JsonDocument res;
  if (deserializeJson(res, payload)) return "";
  const char* text = res["choices"][0]["message"]["content"];
  if (!text) return "";
  String out = text;
  out.trim();
  return out;
}
