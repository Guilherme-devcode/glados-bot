// portal.cpp — ver portal.h.
#include "portal.h"
#include <DNSServer.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_random.h>
#include "app.h"
#include "portal_pagina.h"
#include "rede.h"

static const unsigned long DURACAO_MS = 10UL * 60 * 1000;
static const unsigned long TELA_MS = 4500;
static WebServer* web = nullptr;
static DNSServer dns;
static bool aberto = false;
static bool jaAbriuSozinho = false;
static bool tentou = false;
static unsigned long abertoEm = 0, telaEm = 0, sucessoEm = 0;
static int tela = 0;
static char nomeRede[16], senhaRede[9];

bool portalAberto() { return aberto; }

void portalListar(JsonArray lista, int n) {
  for (int i = 0; i < n && lista.size() < 15; i++) {  // o core já devolve por força do sinal
    String s = WiFi.SSID(i);
    if (s.length() == 0) continue;
    bool repetida = false;
    for (JsonObject o : lista) if (s == (const char*)(o["ssid"] | "")) { repetida = true; break; }
    if (repetida) continue;
    JsonObject o = lista.add<JsonObject>();
    o["ssid"] = s;
    o["rssi"] = WiFi.RSSI(i);
    o["aberta"] = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
  }
}

static void json(JsonDocument& d) {
  String s;
  serializeJson(d, s);
  web->sendHeader("Cache-Control", "no-store");
  web->send(200, "application/json", s);
}

static void rotas() {
  web->on("/redes", HTTP_GET, [] {
    JsonDocument d;
    int n = redeVarredura();
    d["procurando"] = n < 0;
    portalListar(d["redes"].to<JsonArray>(), n < 0 ? 0 : n);
    json(d);
  });
  web->on("/procurar", HTTP_POST, [] { redeVarrer(); web->send(204); });
  web->on("/conectar", HTTP_POST, [] {
    String s = web->arg("ssid"), p = web->arg("senha");
    if (s.length() == 0 || s.length() > 32 || p.length() > 63) { web->send(400); return; }
    tentou = true;
    web->send(204);
    redeTrocar(s, p);
  });
  web->on("/estado", HTTP_GET, [] {
    JsonDocument d;
    d["testando"] = redeTestando();
    d["conectada"] = redeConectada();
    d["tentou"] = tentou;
    d["erro"] = redeErro();
    d["ssid"] = redeSsid();
    json(d);
  });
  // Tudo o mais cai na página: é assim que o celular percebe que é uma rede com portal.
  web->onNotFound([] {
    if (web->hostHeader() != "192.168.4.1") {
      web->sendHeader("Location", "http://192.168.4.1/");
      web->send(302);
      return;
    }
    web->send_P(200, "text/html; charset=utf-8", PORTAL_PAGINA);
  });
}

void portalAbrir() {
  if (aberto) { telaEm = 0; return; }
  uint8_t mac[6];
  WiFi.macAddress(mac);
  snprintf(nomeRede, sizeof nomeRede, "GLaDOS-%02X%02X", mac[4], mac[5]);
  snprintf(senhaRede, sizeof senhaRede, "%08u", (unsigned)(esp_random() % 100000000u));
  WiFi.mode(WIFI_AP_STA);
  if (!WiFi.softAP(nomeRede, senhaRede, 1, 0, 2)) { Serial.println(F("Portal: a rede própria não subiu.")); return; }
  aberto = true;
  tentou = false;
  sucessoEm = 0;
  abertoEm = millis();
  telaEm = 0;
  tela = 0;
  dns.start(53, "*", WiFi.softAPIP());
  web = new WebServer(80);
  rotas();
  web->begin();
  redeVarrer();
  // A senha não sai no Serial: só na tela.
  Serial.printf("Portal aberto na rede %s. A senha está na tela do robô.\n", nomeRede);
}

void portalFechar() {
  if (!aberto) return;
  aberto = false;
  web->stop();
  delete web;
  web = nullptr;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  eye.clearIcons();
  Serial.println(F("Portal fechado."));
}

void portalTick(unsigned long agora) {
  if (!aberto) {
    if (redeSemSaida() && !jaAbriuSozinho) { jaAbriuSozinho = true; portalAbrir(); }
    return;
  }
  dns.processNextRequest();
  web->handleClient();
  if (tentou && !redeTestando() && redeConectada()) {
    if (!sucessoEm) { sucessoEm = agora; eye.clearIcons(); eye.showIcon("ok", "CONECTEI", 4000); }
    if (agora - sucessoEm > 15000) portalFechar();  // tempo de a página mostrar que deu certo
    return;
  }
  // Com sinal: quem abriu nesta volta do loop tem abertoEm depois de `agora`.
  if ((long)(agora - abertoEm) > (long)DURACAO_MS) { portalFechar(); return; }
  if (telaEm == 0 || (long)(agora - telaEm) > (long)TELA_MS) {
    telaEm = agora ? agora : 1;
    eye.clearIcons();
    eye.showIcon("wifi", tela++ % 2 ? (String("SENHA ") + senhaRede).c_str() : (String("REDE ") + nomeRede).c_str(), TELA_MS + 300);
  }
}
