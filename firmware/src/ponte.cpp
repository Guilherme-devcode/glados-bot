// ponte.cpp — cliente WebSocket da ponte com o PC. Ver ponte.h.
// Não testado em hardware ainda: as partes puras (HMAC, texto assinado, comandos)
// têm teste no PC em tests/host/ponte_test.cpp.
#include "ponte.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include <esp_system.h>
#if __has_include(<esp_random.h>)
#include <esp_random.h>
#endif
#if __has_include(<esp_arduino_version.h>)
#include <esp_arduino_version.h>
#endif
#ifndef ESP_ARDUINO_VERSION_MAJOR
#define ESP_ARDUINO_VERSION_MAJOR 2
#endif
#include <lwip/sockets.h>
#include <time.h>
#include "mbedtls/md.h"
#include "config.h"
#include "painel.h"
#include "rede.h"
#include "voz_cliente.h"

static WebSocketsClient ws;
static Ponte* self = nullptr;

static void aoEventoWs(WStype_t tipo, uint8_t* dados, size_t n) {
  if (!self) return;
  switch (tipo) {
    case WStype_CONNECTED: self->aoConectar(); break;
    case WStype_DISCONNECTED: self->aoDesconectar(); break;
    case WStype_TEXT: self->aoReceber((const char*)dados, n); break;
    case WStype_BIN: self->aoReceberBinario(dados, n); break;
    default: break;
  }
}

// ---------- voz: ligação com voz_cliente.cpp ----------
static bool vozPronta() { return self && self->pronta(); }
static bool vozJson(const char* tipo, const char* dados) { return self && self->enviarVoz(tipo, dados); }
static bool vozBinario(const uint8_t* b, size_t n) { return self && self->enviarBinario(b, n); }
static bool vozHmac(const uint8_t* b, size_t n, uint8_t s[32]) { return self && self->hmacBruto(b, n, s); }

// ---------- NVS ----------
void Ponte::carregar() {
  Preferences p;
  p.begin("ponte", true);
  String hex = p.getString("chave", "");
  host_ = p.getString("host", PONTE_HOST);
  porta_ = (uint16_t)p.getUInt("porta", PONTE_PORTA);
  p.end();
  chaveOk_ = ponteproto::deHex(std::string(hex.c_str()), chave_, ponteproto::CHAVE_BYTES);
  hostFixo_ = host_.length() > 0;
}

void Ponte::begin() {
  self = this;
  carregar();
  VozTransporte t;
  t.pronta = vozPronta;
  t.enviarJson = vozJson;
  t.enviarBinario = vozBinario;
  t.hmac = vozHmac;
  vozLigar(t);
  if (!chaveOk_) {
    Serial.println(F("Ponte: sem chave. No PC rode 'npm run parear' e digite aqui 'ponte chave <hex>'."));
  }
}

// ---------- relógio ----------
long long Ponte::agoraS() const {
  time_t t = time(nullptr);
  if (t > 1700000000) return (long long)t;  // NTP sincronizado
  if (offsetOk_) return offsetRelogio_ + (long long)(millis() / 1000);
  return 0;  // desconhecido: só o "ola" sai assim
}

// ---------- conexão ----------
// O connect() da biblioteca para o loop por até 5 s quando o PC está desligado (o firewall descarta o
// pedido em silêncio), e o olho congelava. Antes dele, uma batida na porta que não espera ninguém.
static int batida = -1;
static unsigned long batidaEm = 0, proximaBatida = 0, liberadaAte = 0;

static void pararBatida() { if (batida >= 0) { lwip_close(batida); batida = -1; } }

/** true quando a porta da ponte respondeu há pouco: aí conectar é imediato. */
static bool pcResponde(const String& host, uint16_t porta, unsigned long agora) {
  if (liberadaAte && (long)(liberadaAte - agora) > 0) return true;
  liberadaAte = 0;
  IPAddress ip;
  if (!ip.fromString(host)) return true;  // nome: a biblioteca resolve
  if (batida < 0) {
    if ((long)(agora - proximaBatida) < 0) return false;
    proximaBatida = agora + 3000;
    batida = lwip_socket(AF_INET, SOCK_STREAM, 0);
    if (batida < 0) return false;
    lwip_fcntl(batida, F_SETFL, lwip_fcntl(batida, F_GETFL, 0) | O_NONBLOCK);
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(porta);
    a.sin_addr.s_addr = (uint32_t)ip;
    batidaEm = agora;
    if (lwip_connect(batida, (sockaddr*)&a, sizeof a) < 0 && errno != EINPROGRESS) { pararBatida(); return false; }
  }
  fd_set w;
  FD_ZERO(&w);
  FD_SET(batida, &w);
  timeval ja = {0, 0};
  if (lwip_select(batida + 1, nullptr, &w, nullptr, &ja) > 0) {
    int erro = 0;
    socklen_t n = sizeof erro;
    lwip_getsockopt(batida, SOL_SOCKET, SO_ERROR, &erro, &n);
    pararBatida();
    if (erro) return false;
    liberadaAte = agora + 6000;  // tempo de conectar e trocar o "ola"
    return true;
  }
  if (agora - batidaEm > 2500) pararBatida();
  return false;
}

// A busca por mDNS leva ~3 s: fica em tarefa própria.
static volatile int buscaFase = 0;  // 0 parada, 1 buscando, 2 terminou
static IPAddress buscaIp;
static uint16_t buscaPorta = 0;
static void tarefaBusca(void*) {
  buscaPorta = 0;
  if (MDNS.queryService("glados-ponte", "tcp") > 0) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    buscaIp = MDNS.address(0);
#else
    buscaIp = MDNS.IP(0);
#endif
    buscaPorta = MDNS.port(0);
  }
  buscaFase = 2;
  vTaskDelete(nullptr);
}

void Ponte::descobrir(unsigned long agora) {
  if (buscaFase == 2) {
    buscaFase = 0;
    if (!hostFixo_ && buscaPorta) {
      host_ = buscaIp.toString();
      porta_ = buscaPorta;
      Serial.printf("Ponte achada por mDNS em %s:%u\n", host_.c_str(), porta_);
      return;
    }
  }
  if (hostFixo_ || buscaFase || agora < proximaBusca_) return;
  proximaBusca_ = agora + 30000;
  if (!mdnsIniciado_) mdnsIniciado_ = MDNS.begin("glados");
  if (!mdnsIniciado_) return;
  buscaFase = 1;
  if (xTaskCreate(tarefaBusca, "busca", 4096, nullptr, 1, nullptr) != pdPASS) buscaFase = 0;
}

void Ponte::iniciarWs() {
  ws.begin(host_.c_str(), porta_, "/ws");
  ws.onEvent(aoEventoWs);
  ws.setReconnectInterval(500);  // quem espaça as tentativas é a batida
  pararBatida();
  iniciado_ = true;
}

void Ponte::redeMudou() {
  if (hostFixo_ || conectada_) return;
  host_ = "";
  proximaBusca_ = 0;
  if (iniciado_) { ws.disconnect(); iniciado_ = false; }
}

bool Ponte::enviarPainel(const String& dadosJson) { return pronta_ && enviar("painel", dadosJson); }

void Ponte::tick(unsigned long agora) {
  if (!chaveOk_ || !redeConectada()) return;
  // Achou por mDNS e sumiu há 1 min: o PC pode ter trocado de IP.
  if (conectada_ || !iniciado_) semPonteDesde_ = agora;
  else if (agora - semPonteDesde_ > 60000) { semPonteDesde_ = agora; redeMudou(); }
  if (!iniciado_) {
    if (host_.length() == 0) descobrir(agora);
    if (host_.length() == 0) return;
    iniciarWs();
  }
  if (vozPodeReceber() && (conectada_ || pcResponde(host_, porta_, agora))) ws.loop();  // alto-falante cheio: o TCP segura a ponte por ~40 ms
  if (aguardando_ && (long)(agora - prazoConfirmacao_) > 0) {
    Serial.println(F("Ponte: tempo de confirmacao acabou; plano recusado."));
    recusar();
  }
}

void Ponte::aoConectar() {
  conectada_ = true;
  pronta_ = false;
  enviar("ola", "{\"robo\":\"glados\"}");
}

void Ponte::aoDesconectar() {
  liberadaAte = 0;
  bool estava = conectada_;
  conectada_ = false;
  pronta_ = false;
  aguardando_ = false;
  vozAoDesconectar();
  if (estava) {
    PonteEvento ev;
    ev.tipo = PonteEventoTipo::DESCONECTADA;
    empurrar(ev);
  }
}

// ---------- assinatura ----------
void Ponte::hmacHex(const std::string& texto, char out[65]) const {
  uint8_t mac[32];
  const mbedtls_md_info_t* info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  mbedtls_md_hmac(info, chave_, ponteproto::CHAVE_BYTES, (const unsigned char*)texto.data(), texto.size(), mac);
  std::string h = ponteproto::paraHex(mac, 32);
  memcpy(out, h.c_str(), 65);
}

bool Ponte::hmacBruto(const uint8_t* dados, size_t n, uint8_t saida[32]) const {
  if (!chaveOk_) return false;
  const mbedtls_md_info_t* info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  return mbedtls_md_hmac(info, chave_, ponteproto::CHAVE_BYTES, dados, n, saida) == 0;
}

bool Ponte::enviarVoz(const char* tipo, const char* dadosJson) {
  return pronta_ && strncmp(tipo, "voz.", 4) == 0 && enviar(tipo, dadosJson);
}

bool Ponte::enviarBinario(const uint8_t* dados, size_t n) { return pronta_ && ws.sendBIN(dados, n); }

// O quadro binário traz a própria assinatura; quem confere é a sessão de fala.
void Ponte::aoReceberBinario(const uint8_t* dados, size_t n) {
  if (pronta_) vozAoReceberBinario(dados, n);
}

bool Ponte::enviar(const char* tipo, const String& dadosJson) {
  if (!conectada_) return false;
  uint8_t r[12];
  esp_fill_random(r, sizeof r);
  std::string nonce = ponteproto::paraHex(r, sizeof r);
  long long ts = agoraS();
  std::string texto = ponteproto::textoAssinado(ponteproto::VERSAO, tipo, ts, nonce, dadosJson.c_str());
  char mac[65];
  hmacHex(texto, mac);

  JsonDocument e;
  e["v"] = ponteproto::VERSAO;
  e["tipo"] = tipo;
  e["ts"] = ts;
  e["nonce"] = nonce.c_str();
  e["dados"] = dadosJson;
  e["hmac"] = mac;
  String saida;
  serializeJson(e, saida);
  return ws.sendTXT(saida);
}

void Ponte::aoReceber(const char* dados, size_t n) {
  if (n > 4096) return;
  JsonDocument e;
  if (deserializeJson(e, dados, n)) return;
  const char* tipo = e["tipo"] | "";
  const char* nonce = e["nonce"] | "";
  const char* corpo = e["dados"] | "";
  const char* hmac = e["hmac"] | "";
  long long ts = e["ts"] | 0LL;
  if ((e["v"] | 0) != ponteproto::VERSAO || strlen(hmac) != 64) return;

  // 1) HMAC
  std::string texto = ponteproto::textoAssinado(ponteproto::VERSAO, tipo, ts, nonce, corpo);
  char esperado[65];
  hmacHex(texto, esperado);
  uint8_t a[32], b[32];
  if (!ponteproto::deHex(hmac, a, 32) || !ponteproto::deHex(esperado, b, 32) || !ponteproto::iguaisConstante(a, b, 32)) {
    Serial.println(F("Ponte: mensagem com assinatura invalida descartada."));
    return;
  }
  // 2) relógio e replay (o ola.ok é quem acerta o relógio, então passa sem ele)
  bool ehOla = strcmp(tipo, "ola.ok") == 0;
  if (!ehOla && !ponteproto::relogioOk(ts, agoraS())) { Serial.println(F("Ponte: relogio fora da janela.")); return; }
  if (!guarda_.registrar(nonce)) { Serial.println(F("Ponte: mensagem repetida descartada.")); return; }

  if (vozAoReceberJson(tipo, corpo)) return;  // voz.* e fala.*
  if (!strcmp(tipo, "painel")) { painelReceber(corpo, PainelVia::PONTE); return; }

  JsonDocument c;
  if (deserializeJson(c, corpo)) return;

  PonteEvento ev;
  ev.id = (const char*)(c["id"] | "");
  if (ehOla) {
    acoes_.clear();
    for (JsonObject obj : c["acoes"].as<JsonArray>()) {
      ponteproto::AcaoInfo info;
      info.nome = (const char*)(obj["nome"] | "");
      info.texto = obj["texto"] | false;
      info.confirmar = obj["confirmar"] | false;
      for (JsonVariant r : obj["repos"].as<JsonArray>()) info.repos.push_back((const char*)(r | ""));
      if (!info.nome.empty()) acoes_.push_back(info);
    }
    long long agora = c["agora"] | 0LL;
    if (agora > 1700000000) { offsetRelogio_ = agora - (long long)(millis() / 1000); offsetOk_ = true; }
    pronta_ = true;
    ev.tipo = PonteEventoTipo::CONECTADA;
    ev.texto = String((int)acoes_.size());
  } else if (!strcmp(tipo, "tarefa.aceita")) {
    ev.tipo = PonteEventoTipo::ACEITA;
    ev.icone = (const char*)(c["icone"] | "engrenagem");
  } else if (!strcmp(tipo, "tarefa.progresso")) {
    ev.tipo = PonteEventoTipo::PROGRESSO;
    ev.texto = (const char*)(c["fase"] | "");
    ev.icone = (const char*)(c["icone"] | "engrenagem");
  } else if (!strcmp(tipo, "tarefa.confirmar")) {
    ev.tipo = PonteEventoTipo::CONFIRMAR;
    ev.texto = (const char*)(c["resumo"] | "");
    ev.acao = (const char*)(c["acao"] | "");
    ev.repo = (const char*)(c["repo"] | "");
    long expira = c["expiraS"] | 120L;
    if (expira < 10) expira = 10;
    if (expira > 600) expira = 600;
    // noApp: quem responde é o aplicativo, e o BOOT continua só trocando de modo.
    ev.noApp = c["noApp"] | false;
    aguardando_ = !ev.noApp;
    idPendente_ = ev.id;
    // Fecha um pouco antes da ponte, para nunca aprovar algo que ela já descartou.
    prazoConfirmacao_ = millis() + (unsigned long)(expira - 3) * 1000UL;
  } else if (!strcmp(tipo, "tarefa.fim")) {
    ev.tipo = PonteEventoTipo::FIM;
    ev.sucesso = c["sucesso"] | false;
    ev.texto = (const char*)(c["fala"] | "");
    ev.emocao = (const char*)(c["emocao"] | "NEUTRA");
    ev.icone = (const char*)(c["icone"] | (ev.sucesso ? "ok" : "erro"));
    if (ev.id == idPendente_) aguardando_ = false;
  } else if (!strcmp(tipo, "tarefa.erro")) {
    ev.tipo = PonteEventoTipo::ERRO;
    ev.texto = (const char*)(c["fala"] | "A ponte recusou o pedido.");
    if (ev.id == idPendente_) aguardando_ = false;
  } else if (!strcmp(tipo, "erro")) {
    Serial.print(F("Ponte recusou uma mensagem: "));
    Serial.println((const char*)(c["codigo"] | "?"));
    return;
  } else {
    return;
  }
  empurrar(ev);
}

// ---------- pedidos ----------
bool Ponte::temAcao(const char* nome) const {
  for (const auto& a : acoes_)
    if (a.nome == nome) return true;
  return false;
}

String Ponte::novoId() const {
  uint8_t r[4];
  esp_fill_random(r, sizeof r);
  return String("r") + ponteproto::paraHex(r, sizeof r).c_str();
}

String Ponte::pedir(const String& acao, const String& repo, const String& texto) {
  if (!pronta_ || !temAcao(acao.c_str())) return "";
  String id = novoId();
  JsonDocument c;
  c["id"] = id;
  c["acao"] = acao;
  if (repo.length()) c["repo"] = repo;
  if (texto.length()) c["texto"] = ponteproto::cortarUtf8(texto.c_str(), ponteproto::TEXTO_MAX);
  String d;
  serializeJson(c, d);
  return enviar("tarefa", d) ? id : String("");
}

void Ponte::aprovar() {
  if (!aguardando_) return;
  aguardando_ = false;
  enviar("confirmar", String("{\"id\":\"") + idPendente_ + "\",\"aprovado\":true}");
}

void Ponte::recusar() {
  if (!aguardando_) return;
  aguardando_ = false;
  enviar("confirmar", String("{\"id\":\"") + idPendente_ + "\",\"aprovado\":false}");
}

void Ponte::cancelar() {
  if (idPendente_.length() == 0) return;
  aguardando_ = false;
  enviar("cancelar", String("{\"id\":\"") + idPendente_ + "\"}");
}

// ---------- fila de eventos ----------
void Ponte::empurrar(const PonteEvento& ev) {
  if (n_ == FILA) { ini_ = (ini_ + 1) % FILA; n_--; }  // descarta o mais velho
  fila_[(ini_ + n_) % FILA] = ev;
  n_++;
}

bool Ponte::take(PonteEvento& ev) {
  if (n_ == 0) return false;
  ev = fila_[ini_];
  ini_ = (ini_ + 1) % FILA;
  n_--;
  return true;
}

// ---------- Serial ----------
bool Ponte::comandoSerial(const String& linha, String& resposta) {
  ponteproto::Comando c = ponteproto::interpretar(linha.c_str(), acoes_);
  switch (c.tipo) {
    case ponteproto::Cmd::ESTADO:
    {
      String onde = host_.length() ? String(host_ + ":" + porta_) : String("procurando por mDNS");
      String estado = pronta_ ? String(String("conectada, ") + (int)acoes_.size() + " acoes") : String("desconectada");
      resposta = String("Ponte: ") + (chaveOk_ ? "chave ok" : "sem chave") + ", " + onde + ", " + estado +
                 (aguardando_ ? ". Esperando o botao." : ".");
    }
      return true;
    case ponteproto::Cmd::AJUDA:
      resposta = "ponte | ponte acoes | ponte <acao> [repo] [texto] | ponte nao | ponte cancelar | "
                 "ponte chave <hex> | ponte host <ip> [porta] | ponte host auto. Aprovar: segure o BOOT 2 s.";
      return true;
    case ponteproto::Cmd::ACOES: {
      if (acoes_.empty()) { resposta = "Ponte sem lista de acoes. Ela esta conectada?"; return true; }
      resposta = "";
      for (const auto& a : acoes_) {
        resposta += a.nome.c_str();
        if (!a.repos.empty()) {
          resposta += " [";
          for (size_t i = 0; i < a.repos.size(); i++) { if (i) resposta += ","; resposta += a.repos[i].c_str(); }
          resposta += "]";
        }
        if (a.texto) resposta += " +texto";
        if (a.confirmar) resposta += " (botao)";
        resposta += "; ";
      }
      return true;
    }
    case ponteproto::Cmd::CHAVE: {
      Preferences p;
      p.begin("ponte", false);
      p.putString("chave", c.arg1.c_str());
      p.end();
      chaveOk_ = ponteproto::deHex(c.arg1, chave_, ponteproto::CHAVE_BYTES);
      if (iniciado_) ws.disconnect();
      resposta = "Chave gravada. Limpe o histórico do monitor serial, por favor.";
      return true;
    }
    case ponteproto::Cmd::HOST:
    case ponteproto::Cmd::HOST_AUTO: {
      Preferences p;
      p.begin("ponte", false);
      if (c.tipo == ponteproto::Cmd::HOST_AUTO) {
        p.remove("host");
        host_ = "";
        hostFixo_ = false;
        proximaBusca_ = 0;
      } else {
        host_ = c.arg1.c_str();
        long porta = c.arg2.empty() ? 8787 : atol(c.arg2.c_str());
        porta_ = (uint16_t)((porta > 0 && porta < 65536) ? porta : 8787);
        p.putString("host", host_);
        p.putUInt("porta", porta_);
        hostFixo_ = true;
      }
      p.end();
      if (iniciado_) { ws.disconnect(); iniciado_ = false; }
      resposta = host_.length() ? String("Ponte: vou conectar em " + host_ + ":" + porta_) : String("Ponte: vou procurar por mDNS.");
      return true;
    }
    case ponteproto::Cmd::RECUSAR:
      if (!aguardando_) { resposta = "Nao ha nada esperando confirmacao."; return true; }
      recusar();
      resposta = "";
      return true;
    case ponteproto::Cmd::CANCELAR:
      cancelar();
      resposta = "Pedi para a ponte cancelar a tarefa.";
      return true;
    case ponteproto::Cmd::SIM_PROIBIDO:
      resposta = "";  // o main.cpp fala a frase da GLaDOS
      return false;
    case ponteproto::Cmd::TAREFA: {
      if (aguardando_) { resposta = "Primeiro decida a tarefa que espera o botao."; return true; }
      String id = pedir(c.acao.c_str(), c.repo.c_str(), c.texto.c_str());
      resposta = id.length() ? "" : "A ponte nao esta pronta.";
      return true;
    }
    case ponteproto::Cmd::ERRO:
    default:
      resposta = String("Ponte: ") + c.erro.c_str();
      return true;
  }
}
