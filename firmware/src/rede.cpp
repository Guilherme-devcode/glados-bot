// rede.cpp — Wi-Fi, relógio (NTP) e watchdog. Ver rede.h.
// A rede em si não foi testada em hardware; a máquina de estados tem teste no PC.
#include "rede.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_task_wdt.h>
#include <atomic>
#include <time.h>
#include "config.h"
#include "http_tarefa.h"
#include "notifier.h"
#include "rede_estado.h"
#include "weather.h"

static const uint32_t WDT_S = 10;

static rede::Maquina maquina;
// Vem dos eventos, não do WiFi.status(): no core 2.0.17 o status continua
// "conectado" quando a queda é por AUTH_EXPIRE.
static std::atomic<bool> temIp{false};
static std::atomic<bool> conectada{false};
extern Notifier notifier;  // main.cpp

static void aoEventoWifi(arduino_event_id_t ev) {
  if (ev == ARDUINO_EVENT_WIFI_STA_GOT_IP) temIp = true;
  else if (ev == ARDUINO_EVENT_WIFI_STA_DISCONNECTED || ev == ARDUINO_EVENT_WIFI_STA_LOST_IP) temIp = false;
}

bool redeConectada() { return conectada; }

long long redeRelogioUtc() {
  time_t t = time(nullptr);
  return t > 1700000000 ? (long long)t : 0;
}

void redeAlimentar() { esp_task_wdt_reset(); }

// O DNS do core espera até ~15 s, sem como encurtar, e o "ponte host <nome>"
// passa por aqui no loop. Quem chama sai da vigilância só durante a consulta
// (limitada pelo lwIP) e volta com o prazo zerado. Ligado por -Wl,--wrap no platformio.ini.
extern "C" int __real__ZN16WiFiGenericClass10hostByNameEPKcR9IPAddress(const char* nome, IPAddress& ip);
extern "C" int __wrap__ZN16WiFiGenericClass10hostByNameEPKcR9IPAddress(const char* nome, IPAddress& ip) {
  bool vigiada = esp_task_wdt_status(nullptr) == ESP_OK;
  if (vigiada) esp_task_wdt_delete(nullptr);
  int r = __real__ZN16WiFiGenericClass10hostByNameEPKcR9IPAddress(nome, ip);
  if (vigiada) esp_task_wdt_add(nullptr);
  return r;
}

static void aplicar(rede::Acao a) {
  switch (a) {
    case rede::Acao::CONECTAR:
      WiFi.begin(WIFI_SSID, WIFI_PASS);
      break;
    case rede::Acao::DESISTIR:
      WiFi.disconnect();
      Serial.printf("Wi-Fi não conectou. Tento de novo em %u s; sigo offline.\n", (unsigned)(maquina.esperaMs() / 1000));
      break;
    case rede::Acao::SUBIU:
      conectada = true;
      // A cada subida: o relógio pode ter andado errado enquanto ela estava fora.
      configTzTime("BRT3", "pool.ntp.org", "time.nist.gov");
      Serial.print(F("Wi-Fi conectado: "));
      Serial.println(WiFi.localIP());
      break;
    case rede::Acao::CAIU:
      conectada = false;
      Serial.println(F("Wi-Fi caiu. Vou reconectar sozinha."));
      break;
    case rede::Acao::NADA:
      break;
  }
}

void redeBegin() {
  esp_task_wdt_init(WDT_S, true);  // o padrão do core é 5 s
  bool temSsid = strlen(WIFI_SSID) > 0;
  if (temSsid) {
    WiFi.persistent(false);        // a senha já está no firmware; não gasta a flash
    WiFi.setAutoReconnect(false);  // quem reconecta é a máquina de estados
    WiFi.onEvent(aoEventoWifi);
    httpBegin();
  } else {
    Serial.println(F("Sem Wi-Fi configurado. Modo offline."));
  }
  aplicar(maquina.begin(millis(), temSsid));
}

void redeTick(unsigned long agora) {
  // Só vigia o loop depois que o setup() terminou. Daqui em diante o core
  // alimenta a cada volta do loop().
  static bool vigiando = false;
  if (!vigiando) { enableLoopWDT(); vigiando = true; }
  redeAlimentar();

  aplicar(maquina.tick(agora, temIp));

  HttpResposta r;
  while (httpColher(r)) {
    if (r.tipo == HttpTipo::CLIMA) weatherResposta(r);
    else notifier.aoResposta(r);
  }
  weatherTick(agora);
}
