// rede.cpp — Wi-Fi, relógio (NTP) e watchdog. Ver rede.h.
// A rede em si não foi testada em hardware; a máquina de estados tem teste no PC.
#include "rede.h"
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_task_wdt.h>
#include <atomic>
#include <time.h>
#include "config.h"
#include "http_tarefa.h"
#include "notifier.h"
#include "ponte.h"
#include "portal.h"
#include "rede_estado.h"
#include "weather.h"

static const uint32_t WDT_S = 10;

static rede::Maquina maquina;
// Vem dos eventos, não do WiFi.status(): no core 2.0.17 o status continua
// "conectado" quando a queda é por AUTH_EXPIRE.
static std::atomic<bool> temIp{false};
static std::atomic<bool> conectada{false};
extern Notifier notifier;  // main.cpp
extern Ponte ponte;

static String ssid, senha;            // em uso
static String ssidAntes, senhaAntes;  // para voltar se a rede nova falhar
static bool testando = false;
static bool jaConectou = false;
static int falhas = 0;
static const char* erroTroca = "";
static std::atomic<int> motivoQueda{0};
static std::atomic<bool> varrendo{false};
static unsigned long varreduraEm = 0;
static const unsigned long VARREDURA_MS = 15000;

static void aoEventoWifi(arduino_event_id_t ev, arduino_event_info_t info) {
  if (ev == ARDUINO_EVENT_WIFI_STA_DISCONNECTED && info.wifi_sta_disconnected.reason != WIFI_REASON_ASSOC_LEAVE)
    motivoQueda = info.wifi_sta_disconnected.reason;
  if (ev == ARDUINO_EVENT_WIFI_SCAN_DONE) varrendo = false;
  if (ev == ARDUINO_EVENT_WIFI_STA_GOT_IP) temIp = true;
  else if (ev == ARDUINO_EVENT_WIFI_STA_DISCONNECTED || ev == ARDUINO_EVENT_WIFI_STA_LOST_IP) temIp = false;
}

bool redeConectada() { return conectada; }
const String& redeSsid() { return ssid; }
bool redeTestando() { return testando; }
const char* redeErro() { return erroTroca; }
bool redeSemSaida() { return !jaConectou && falhas >= 3; }
RedeSit redeSituacao() {
  if (conectada) return RedeSit::CONECTADA;
  return ssid.length() ? RedeSit::CONECTANDO : RedeSit::SEM;
}

void redeVarrer() {
  if (varrendo) return;
  WiFi.scanDelete();
  varreduraEm = millis();
  varrendo = true;
  if (WiFi.scanNetworks(true) == WIFI_SCAN_FAILED) varrendo = false;
}
int redeVarredura() {
  // O scanComplete() desiste em 6 s, e com o robô conectado a busca leva mais que isso:
  // só pergunta depois do aviso de fim.
  if (varrendo && millis() - varreduraEm < VARREDURA_MS) return -1;
  varrendo = false;
  int n = WiFi.scanComplete();
  return n < 0 ? 0 : n;
}

static const char* motivoTexto(int m) {
  if (m == WIFI_REASON_NO_AP_FOUND) return "nao_achada";
  if (m == WIFI_REASON_AUTH_FAIL || m == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT || m == WIFI_REASON_HANDSHAKE_TIMEOUT) return "senha";
  return "falhou";
}

static void gravarRede() {
  Preferences p;
  p.begin("rede", false);
  p.putString("ssid", ssid);
  p.putString("senha", senha);
  p.end();
}

static void lerRede() {
  Preferences p;
  p.begin("rede", false);  // cria na primeira vez, sem encher o Serial de erro
  bool gravada = p.isKey("ssid");
  ssid = gravada ? p.getString("ssid") : String(WIFI_SSID);
  senha = gravada ? p.getString("senha", "") : String(WIFI_PASS);
  p.end();
}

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
      WiFi.begin(ssid.c_str(), senha.c_str());
      break;
    case rede::Acao::DESISTIR:
      WiFi.disconnect();
      if (testando) {
        testando = false;
        erroTroca = motivoTexto(motivoQueda);
        ssid = ssidAntes;
        senha = senhaAntes;
        Serial.println(F("A rede nova não conectou. Voltei para a anterior."));
        aplicar(maquina.begin(millis(), ssid.length() > 0));
        break;
      }
      falhas++;
      Serial.printf("Wi-Fi não conectou. Tento de novo em %u s; sigo offline.\n", (unsigned)(maquina.esperaMs() / 1000));
      break;
    case rede::Acao::SUBIU:
      conectada = true;
      jaConectou = true;
      falhas = 0;
      if (testando) { testando = false; erroTroca = ""; gravarRede(); }
      ponte.redeMudou();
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
  lerRede();
  bool temSsid = ssid.length() > 0;
  // Liga mesmo sem rede gravada: o app ou o portal podem trazer uma a qualquer hora.
  WiFi.persistent(false);        // quem grava a rede é a NVS "rede"
  WiFi.setAutoReconnect(false);  // quem reconecta é a máquina de estados
  WiFi.onEvent(aoEventoWifi);
  WiFi.mode(WIFI_STA);
  httpBegin();
  if (!temSsid) {
    Serial.println(F("Sem Wi-Fi configurado. Modo offline."));
  }
  aplicar(maquina.begin(millis(), temSsid));
}

void redeTrocar(const String& novoSsid, const String& novaSenha) {
  if (!testando) { ssidAntes = ssid; senhaAntes = senha; }
  ssid = novoSsid;
  senha = novaSenha;
  testando = true;
  erroTroca = "";
  motivoQueda = 0;
  WiFi.disconnect();
  temIp = false;
  conectada = false;
  aplicar(maquina.begin(millis(), true));
}

void redeTick(unsigned long agora) {
  // Só vigia o loop depois que o setup() terminou. Daqui em diante o core
  // alimenta a cada volta do loop().
  static bool vigiando = false;
  if (!vigiando) { enableLoopWDT(); vigiando = true; }
  redeAlimentar();

  // Com o portal aberto, tentar a rede antiga derrubaria o celular a cada troca de canal.
  if (conectada || testando || !portalAberto()) aplicar(maquina.tick(agora, temIp));

  HttpResposta r;
  while (httpColher(r)) {
    if (r.tipo == HttpTipo::CLIMA) weatherResposta(r);
    else notifier.aoResposta(r);
  }
  weatherTick(agora);
}
