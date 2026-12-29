// notifier.cpp — servidor do /notify e avisos do GitHub. Não testado em hardware;
// o leitor HTTP e o verificador têm teste no PC (tests/host/notify_test.cpp).
#include "notifier.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <nvs.h>
#include "config.h"
#include "mbedtls/md.h"
#include "notify_proto.h"
#include "portal.h"
#include "rede.h"

// Não usa o WebServer do core: ele espera o corpo dentro do loop() e reserva a
// memória que o Content-Length pedir, antes de qualquer assinatura.
static const unsigned long CLIENTE_MS = 3000;  // prazo total de cada conexão
static WiFiServer servidor(80);
static WiFiClient cliente;
static notify::Requisicao req;
static notify::Guarda guarda;
static bool ouvindo = false;
static bool atendendo = false;
static unsigned long clienteEm = 0;
static unsigned long chaveEm = 0;

// Lida a cada pedido: trocar a chave no Serial vale na hora, sem reiniciar.
static bool lerChave(uint8_t out[32]) {
  // nvs direto, e não Preferences: sem chave gravada, ele encheria o Serial de erro.
  char hex[65] = "";
  size_t n = sizeof hex;
  nvs_handle_t h;
  if (nvs_open("ponte", NVS_READONLY, &h) != ESP_OK) return false;
  bool ok = nvs_get_str(h, "chave", hex, &n) == ESP_OK;
  nvs_close(h);
  return ok && ponteproto::deHex(hex, out, 32);
}

static void hmacSha256(const uint8_t* chave, const std::string& texto, uint8_t out[32]) {
  mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), chave, 32,
                  (const unsigned char*)texto.data(), texto.size(), out);
}

void Notifier::begin() {
  chaveEm = millis() - 10000;  // procura a chave já no primeiro tick com rede
  proximaConsulta_ = millis() + 15000;
}

// ---------- fila ----------
void Notifier::empurrar(const char* icone, const char* texto, bool comentar) {
  if (n_ == FILA) { ini_ = (ini_ + 1) % FILA; n_--; }  // descarta o mais velho
  Aviso& a = fila_[(ini_ + n_) % FILA];
  strlcpy(a.icone, icone, sizeof a.icone);
  strlcpy(a.texto, texto, sizeof a.texto);
  a.comentar = comentar;
  n_++;
}

bool Notifier::take(String& icone, String& texto) {
  redeAlimentar();  // meio do loop(): depois da ponte, antes das falas das rotinas
  if (n_ == 0) return false;
  icone = fila_[ini_].icone;
  texto = fila_[ini_].texto;
  ini_ = (ini_ + 1) % FILA;
  n_--;
  return true;
}

bool Notifier::takeMeeting(int& minutos) {
  redeAlimentar();
  if (meetMin_ <= 0) return false;
  minutos = meetMin_; meetMin_ = 0;
  return true;
}

// ---------- loop ----------
void Notifier::tick(unsigned long now) {
  redeAlimentar();
  if (redeRelogioUtc() > 0) guarda.iniciar(redeRelogioUtc());
  if (portalAberto()) {  // o portal precisa da porta 80
    if (ouvindo) { cliente.stop(); atendendo = false; servidor.end(); ouvindo = false; }
    return;
  }
  if (!redeConectada()) return;

  if (ouvindo) {
    servir(now);
  } else if (now - chaveEm >= 10000) {
    chaveEm = now;
    uint8_t chave[32];
    if (lerChave(chave)) {
      servidor.begin();  // escuta em qualquer IP: continua valendo nas reconexões
      ouvindo = true;
      Serial.print(F("Avisos assinados em http://"));
      Serial.print(WiFi.localIP());
      Serial.println(F("/notify (tools/notificar.py)"));
    }
  }

  if (strlen(GITHUB_REPO) > 0 && (long)(now - proximaConsulta_) >= 0 && redeRelogioUtc() > 0) {
    proximaConsulta_ = now + GITHUB_POLL_MS;
    httpPedir(HttpTipo::PRS);
    httpPedir(HttpTipo::EXECUCOES);
  }
}

// ---------- /notify ----------
// Um cliente por vez, sem esperar: lê o que já chegou e volta no próximo tick.
void Notifier::servir(unsigned long now) {
  if (!atendendo) {
    cliente = servidor.available();
    if (!cliente) return;
    atendendo = true;
    clienteEm = now;
    req.limpar();
  }
  int cota = 512;
  while (!req.pronta() && cota-- > 0 && cliente.available() > 0) {
    int c = cliente.read();
    if (c < 0) break;
    req.alimentar((char)c);
  }
  if (req.pronta()) {
    responder();
  } else if (now - clienteEm < CLIENTE_MS && cliente.connected()) {
    return;
  }
  cliente.stop();
  atendendo = false;
}

void Notifier::responder() {
  uint8_t chave[32];
  bool temChave = req.erro == 0 && lerChave(chave);
  notify::Veredito v = notify::verificar(req, temChave ? chave : nullptr, redeRelogioUtc(), guarda, hmacSha256);
  if (v.status == 200 && !aplicar(req.corpo, req.tamCorpo)) v = {400, "json invalido"};

  char saida[224];
  int n = snprintf(saida, sizeof saida,
                   "HTTP/1.1 %d %s\r\n%sContent-Type: text/plain; charset=utf-8\r\nContent-Length: %u\r\nConnection: close\r\n\r\n%s\n",
                   v.status, v.status == 200 ? "OK" : "Recusado", v.status == 405 ? "Allow: POST\r\n" : "",
                   (unsigned)strlen(v.motivo) + 1, v.motivo);
  cliente.write((const uint8_t*)saida, n);
}

bool Notifier::aplicar(const char* json, size_t n) {
  JsonDocument d;
  if (deserializeJson(d, json, n) || !d.is<JsonObject>()) return false;
  const char* icone = d["icon"] | "sino";
  empurrar(*icone ? icone : "sino", d["text"] | "", d["say"] | false);
  int min = d["meeting"] | 0;
  if (min > 0) meetMin_ = min > 480 ? 480 : min;
  return true;
}

// ---------- GitHub ----------
void Notifier::aoResposta(const HttpResposta& r) {
  if (!r.ok) return;
  if (r.tipo == HttpTipo::PRS) {
    if (ultimoPr_ >= 0 && r.pr > ultimoPr_) {
      char t[24];
      snprintf(t, sizeof t, "PR #%ld", r.pr);
      empurrar("pr", t, true);
    }
    if (r.pr > ultimoPr_) ultimoPr_ = r.pr;  // a primeira leitura só memoriza
  } else if (r.tipo == HttpTipo::EXECUCOES && strcmp(r.exec, ultimaExec_)) {
    if (ultimaExec_[0]) empurrar(r.sucesso ? "ok" : "erro", r.sucesso ? "BUILD OK" : "BUILD FALHOU", true);
    strlcpy(ultimaExec_, r.exec, sizeof ultimaExec_);
  }
}
