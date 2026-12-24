#pragma once
// secrets.example.h — COPIE para secrets.h e preencha.
// secrets.h NUNCA vai para o git (está no .gitignore).
// Sem preencher, a GLaDOS funciona offline.

#define WIFI_SSID ""
#define WIFI_PASS ""

// Notificações: ícones animados no lugar do olho.
// O POST /notify usa a chave da ponte ("ponte chave <hex>" no Serial): nada a pôr aqui.
#define GITHUB_REPO ""   // ex.: "Guilherme-devcode/glados-bot"
#define GITHUB_TOKEN ""  // opcional

// Ponte com o Claude Code no PC (opcional). Vazio = acha por mDNS.
// A chave da ponte não fica aqui: use "ponte chave <hex>" no Serial.
#define PONTE_HOST ""  // ex.: "192.168.0.10"
#define PONTE_PORTA 8787
