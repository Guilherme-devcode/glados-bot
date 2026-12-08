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
      self->comentar_ = server->arg("say") == "1";
      if (server->hasArg("meeting")) self->meetMin_ = server->arg("meeting").toInt();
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

bool Notifier::takeMeeting(int& minutos) {
  if (meetMin_ <= 0) return false;
  minutos = meetMin_; meetMin_ = 0;
  return true;
}

void Notifier::tick(unsigned long now) {
  if (!ativo_) return;
  if (server) server->handleClient();
  if (strlen(GITHUB_REPO) > 0 && now >= proximaConsulta_ && !pend_) {
    proximaConsulta_ = now + GITHUB_POLL_MS;
    consultarGithub();
    if (!pend_) consultarRuns();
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
      icone_ = "pr"; texto_ = String("PR #") + n; pend_ = true; comentar_ = true;
    }
  }
  http.end();
}

// Última execução do GitHub Actions: sucesso -> "ok", falha -> "erro".
void Notifier::consultarRuns() {
  if (WiFi.status() != WL_CONNECTED) return;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String url = String("https://api.github.com/repos/") + GITHUB_REPO + "/actions/runs?per_page=1&status=completed";
  if (!http.begin(client, url)) return;
  http.setTimeout(4000);
  http.addHeader("User-Agent", "glados-bot");
  http.addHeader("Accept", "application/vnd.github+json");
  if (strlen(GITHUB_TOKEN) > 0) http.addHeader("Authorization", String("Bearer ") + GITHUB_TOKEN);
  if (http.GET() == 200) {
    String corpo = http.getString();
    int i = corpo.indexOf("\"id\":");
    int k = corpo.indexOf("\"conclusion\":\"");
    if (i >= 0 && k >= 0) {
      String id = corpo.substring(i + 5, corpo.indexOf(',', i));
      bool ok = corpo.substring(k + 14, k + 21).startsWith("success");
      if (ultimoRun_.length() == 0) ultimoRun_ = id;
      else if (id != ultimoRun_) {
        ultimoRun_ = id;
        icone_ = ok ? "ok" : "erro"; texto_ = ok ? "BUILD OK" : "BUILD FALHOU";
        pend_ = true; comentar_ = true;
      }
    }
  }
  http.end();
}
