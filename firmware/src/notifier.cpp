// notifier.cpp — endpoint /notify e consulta de PRs. Não testado em hardware.
#include "notifier.h"
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "config.h"

static WebServer* server = nullptr;
static Notifier* self = nullptr;

void Notifier::begin() {
  if (WiFi.status() != WL_CONNECTED) return;
  self = this;
  ativo_ = true;
  if (strlen(NOTIFY_TOKEN) > 0) {
    server = new WebServer(80);
    server->on("/notify", []() {
      if (server->arg("token") != NOTIFY_TOKEN) { server->send(403, "text/plain", "token invalido"); return; }
      String icone = server->arg("icon");
      if (icone.length() == 0) icone = "sino";
      self->icone_ = icone;
      self->texto_ = server->arg("text");
      self->pend_ = true;
      server->send(200, "text/plain", "ok");
    });
    server->begin();
    Serial.print(F("Notificacoes em http://")); Serial.print(WiFi.localIP()); Serial.println(F("/notify"));
  }
  proximaConsulta_ = millis() + 15000;
}

bool Notifier::take(String& icone, String& texto) {
  if (!pend_) return false;
  icone = icone_; texto = texto_; pend_ = false;
  return true;
}

void Notifier::tick(unsigned long now) {
  if (!ativo_) return;
  if (server) server->handleClient();
  if (strlen(GITHUB_REPO) > 0 && now >= proximaConsulta_ && !pend_) {
    proximaConsulta_ = now + GITHUB_POLL_MS;
    consultarGithub();
  }
}

// Procura "number": N no primeiro item da lista de PRs abertos.
void Notifier::consultarGithub() {
  if (WiFi.status() != WL_CONNECTED) return;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String url = String("https://api.github.com/repos/") + GITHUB_REPO + "/pulls?state=open&per_page=1";
  if (!http.begin(client, url)) return;
  http.setTimeout(4000);
  http.addHeader("User-Agent", "glados-bot");
  http.addHeader("Accept", "application/vnd.github+json");
  if (strlen(GITHUB_TOKEN) > 0) http.addHeader("Authorization", String("Bearer ") + GITHUB_TOKEN);
  int code = http.GET();
  if (code == 200) {
    String corpo = http.getString();
    int i = corpo.indexOf("\"number\":");
    long n = 0;
    if (i >= 0) n = corpo.substring(i + 9, corpo.indexOf(',', i)).toInt();
    if (ultimoPr_ < 0) ultimoPr_ = n;  // primeira leitura: só memoriza
    else if (n > ultimoPr_) {
      ultimoPr_ = n;
      icone_ = "pr"; texto_ = String("PR #") + n; pend_ = true;
    }
  }
  http.end();
}
