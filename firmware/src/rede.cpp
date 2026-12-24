// rede.cpp — Wi-Fi e relógio (NTP). Ver rede.h.
#include "rede.h"
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "config.h"

void redeBegin() {
  // Wi-Fi opcional: sem SSID, pula — a assistente continua offline.
  if (strlen(WIFI_SSID) > 0) {
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    unsigned long inicio = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - inicio < 10000) delay(200);
    if (WiFi.status() == WL_CONNECTED) {
      configTime(0, 0, "pool.ntp.org", "time.nist.gov");
      setenv("TZ", "BRT3", 1);
      tzset();
      Serial.println("Wi-Fi conectado. LLM disponível se a chave estiver configurada.");
    } else {
      Serial.println("Wi-Fi não conectou. Continuando offline — sem drama.");
    }
  } else {
    Serial.println("Sem Wi-Fi configurado. Modo offline.");
  }
}

void redeTick(unsigned long agora) { (void)agora; }
