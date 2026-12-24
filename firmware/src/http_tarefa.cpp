// http_tarefa.cpp — ver http_tarefa.h. Não testado em hardware; a leitura da
// resposta e a validação da cadeia TLS têm teste no PC (http_test, tls_test).
#include "http_tarefa.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_task_wdt.h>
#include "config.h"
#include "http_resposta.h"
#include "rede.h"
#include "tls_raizes.h"

// data/cert/x509_crt_bundle, embutido por board_build.embed_files.
extern const uint8_t bundleRaizes[] asm("_binary_data_cert_x509_crt_bundle_start");

// Somados ficam abaixo dos 10 s do watchdog; entre as etapas ele é alimentado.
static const uint32_t CONEXAO_S = 3;
static const uint32_t HANDSHAKE_S = 5;
static const uint32_t RESPOSTA_MS = 8000;

static QueueHandle_t pedidos = nullptr;
static QueueHandle_t respostas = nullptr;
static bool andando[HTTP_TIPOS];  // só a tarefa do loop() mexe

// O setCACertBundle() do core chama esta função para instalar o verificador
// dele; trocamos pelo nosso (ver o porquê em tls_raizes.h). -Wl,--wrap no platformio.ini.
static tls::Contexto contextoTls;
extern "C" esp_err_t __real_arduino_esp_crt_bundle_attach(void* conf);
extern "C" esp_err_t __wrap_arduino_esp_crt_bundle_attach(void* conf) {
  esp_err_t r = __real_arduino_esp_crt_bundle_attach(conf);
  contextoTls = tls::Contexto();
  contextoTls.bundle = bundleRaizes;
  contextoTls.agora = redeRelogioUtc;
  if (conf) mbedtls_ssl_conf_verify((mbedtls_ssl_config*)conf, tls::verificar, &contextoTls);
  return r;
}

static httpres::Leitor leitor;  // 6 KB: fora da pilha

static bool baixar(const char* host, const char* caminho, bool github) {
  IPAddress ip;
  if (!WiFi.hostByName(host, ip)) return false;
  redeAlimentar();

  WiFiClientSecure cliente;
  cliente.setCACertBundle(bundleRaizes);
  cliente.setTimeout(CONEXAO_S);
  cliente.setHandshakeTimeout(HANDSHAKE_S);
  // Pelo IP já resolvido; o nome vai no SNI e na conferência do certificado.
  if (!cliente.connect(ip, 443, host, nullptr, nullptr, nullptr)) return false;
  redeAlimentar();

  char req[512];
  int n = snprintf(req, sizeof req, "GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: glados-bot\r\nConnection: close\r\n%s%s%s%s\r\n",
                   caminho, host, github ? "Accept: application/vnd.github+json\r\n" : "",
                   github && strlen(GITHUB_TOKEN) ? "Authorization: Bearer " : "",
                   github && strlen(GITHUB_TOKEN) ? GITHUB_TOKEN : "",
                   github && strlen(GITHUB_TOKEN) ? "\r\n" : "");
  if (n <= 0 || n >= (int)sizeof req || cliente.write((const uint8_t*)req, n) != (size_t)n) { cliente.stop(); return false; }

  leitor.limpar();
  uint8_t buf[256];
  unsigned long inicio = millis();
  while (!leitor.completo() && millis() - inicio < RESPOSTA_MS) {
    redeAlimentar();
    int lidos = cliente.read(buf, sizeof buf);
    for (int i = 0; i < lidos; i++) leitor.alimentar((char)buf[i]);
    if (lidos <= 0) {
      if (!cliente.connected()) break;
      vTaskDelay(pdMS_TO_TICKS(20));
    }
  }
  cliente.stop();
  return leitor.status() == 200;
}

static void executar(HttpTipo tipo, HttpResposta& r) {
  r = HttpResposta();
  r.tipo = tipo;
  // Sem relógio não há como conferir a validade do certificado.
  if (!redeConectada() || redeRelogioUtc() == 0) return;
  switch (tipo) {
    case HttpTipo::CLIMA:
      r.ok = baixar("api.open-meteo.com",
                    "/v1/forecast?latitude=" WEATHER_LAT "&longitude=" WEATHER_LON
                    "&current=temperature_2m,weather_code&timezone=auto", false) &&
             httpres::clima(leitor.corpo(), r.temp, r.codigo);
      break;
    case HttpTipo::PRS:
      r.ok = baixar("api.github.com", "/repos/" GITHUB_REPO "/pulls?state=open&per_page=1", true) &&
             httpres::prMaisNovo(leitor.corpo(), r.pr);
      break;
    case HttpTipo::EXECUCOES:
      r.ok = baixar("api.github.com", "/repos/" GITHUB_REPO "/actions/runs?per_page=1&status=completed", true) &&
             httpres::ultimaExecucao(leitor.corpo(), r.exec, sizeof r.exec, r.sucesso);
      break;
  }
}

static void tarefa(void*) {
  esp_task_wdt_add(nullptr);
  for (;;) {
    redeAlimentar();
    HttpTipo tipo;
    if (xQueueReceive(pedidos, &tipo, pdMS_TO_TICKS(2000)) != pdTRUE) continue;
    HttpResposta r;
    executar(tipo, r);
    xQueueSend(respostas, &r, portMAX_DELAY);  // nunca enche: no máximo 1 pedido por tipo
  }
}

void httpBegin() {
  if (pedidos) return;
  pedidos = xQueueCreate(HTTP_TIPOS, sizeof(HttpTipo));
  respostas = xQueueCreate(HTTP_TIPOS, sizeof(HttpResposta));
  // Núcleo 0, junto do Wi-Fi: a conta do TLS não disputa com o rosto (núcleo 1).
  if (!pedidos || !respostas || xTaskCreatePinnedToCore(tarefa, "http", 12288, nullptr, 1, nullptr, 0) != pdPASS) {
    Serial.println(F("Sem memória para a tarefa de rede: clima e GitHub desligados."));
    if (pedidos) { vQueueDelete(pedidos); pedidos = nullptr; }
  }
}

bool httpPedir(HttpTipo tipo) {
  bool& a = andando[(int)tipo];
  if (!pedidos || a) return false;
  a = xQueueSend(pedidos, &tipo, 0) == pdTRUE;
  return a;
}

bool httpColher(HttpResposta& r) {
  if (!pedidos || xQueueReceive(respostas, &r, 0) != pdTRUE) return false;
  andando[(int)r.tipo] = false;
  return true;
}
