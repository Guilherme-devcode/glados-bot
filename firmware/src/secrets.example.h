#pragma once
// secrets.example.h — COPIE para secrets.h e preencha.
// secrets.h NUNCA vai para o git (está no .gitignore).
// Sem preencher, a GLaDOS funciona offline.

#define WIFI_SSID ""
#define WIFI_PASS ""
#define LLM_API_KEY ""  // chave de um provedor compatível com OpenAI
#define LLM_BASE_URL "https://api.openai.com/v1"
#define LLM_MODEL "gpt-4o-mini"
#define LLM_ENDPOINT "https://api.openai.com/v1/chat/completions"
#define LLM_TIMEOUT_MS 15000
#define LLM_MAX_TOKENS 220

// Notificações: ícones animados no lugar do olho.
#define NOTIFY_TOKEN ""  // ex.: "troque-esta-senha"; habilita http://<ip>/notify
#define GITHUB_REPO ""   // ex.: "Guilherme-devcode/glados-bot"
#define GITHUB_TOKEN ""  // opcional

// Ponte com o Claude Code no PC (opcional). Vazio = acha por mDNS.
// A chave da ponte não fica aqui: use "ponte chave <hex>" no Serial.
#define PONTE_HOST ""  // ex.: "192.168.0.10"
#define PONTE_PORTA 8787
