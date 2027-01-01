// painel.cpp — ver painel.h.
#include "painel.h"
#include <ArduinoJson.h>
#include <Preferences.h>
#include <WiFi.h>
#include <mbedtls/base64.h>
#include <esp_system.h>
#include "app.h"
#include "audio.h"
#include "despertador.h"
#include "gesto.h"
#include "jogos.h"
#include "portal.h"
#include "rede.h"
#include "tela_codec.h"
#include "voz_cliente.h"

static const unsigned long OUVINTE_MS = 15000;  // sem pedido por esse tempo, param os avisos
static unsigned long usbAte = 0, ponteAte = 0;
static bool usbOuve = false, ponteOuve = false;

// O pedido da ponte chega de dentro do ws.loop(): fica na fila até o próximo tick.
static const int FILA = 4;
static String fila[FILA];
static PainelVia vias[FILA];
static int nFila = 0;

static bool varrendo = false;
static PainelVia varreduraVia = PainelVia::USB;
static bool trocando = false;

// Espelho da tela: o app renova o pedido a cada poucos segundos; sem ele, nada sai.
static const unsigned long TELA_PEDIDO_MS = 12000, TELA_CHAVE_MS = 2000, TELA_WIFI_MS = 80, TELA_USB_MS = 160;
static bool telaVista = false, telaChave = true;
static unsigned long telaAte = 0, telaUltima = 0, telaChaveEm = 0;
static uint32_t telaSeq = 0;

static unsigned long gravarEm = 0;
static bool gravarPendente = false;

static void mandar(JsonDocument& d, PainelVia via) {
  String s;
  serializeJson(d, s);
  if (via == PainelVia::USB) { Serial.print(F("@painel ")); Serial.println(s); }
  else ponte.enviarPainel(s);
}

static void avisar(JsonDocument& d) {
  if (usbOuve) mandar(d, PainelVia::USB);
  if (ponteOuve) mandar(d, PainelVia::PONTE);
}

void painelBegin() {
  Preferences p;
  p.begin("painel", false);
  audioFixarVolume(p.getInt("volume", audioVolume()));
  mudarBrilho(p.getInt("brilho", brilho()));
  int mov = p.getInt("mov", 2);
  // A tensão caiu e a placa reiniciou: quase sempre são os servos sem a bateria.
  if (esp_reset_reason() == ESP_RST_BROWNOUT && mov > 0) {
    mov--;
    p.putInt("mov", mov);
    Serial.println(F("[servos] a tensao caiu; movimentos menores. Ligue a bateria (chave POWER) para os amplos."));
  }
  gimbal.amplitude(mov);
  vozMudarEscuta(p.getBool("escuta", vozEscutaContinua()));
  seguidor.ligar(p.getBool("seguir", true));
  seguidor.inverter(p.getBool("invx", false), p.getBool("invy", false));
  p.end();
}

static void gravarDepois() { gravarPendente = true; gravarEm = millis() + 1500; }  // arrastar o controle grava uma vez só

static void estado(PainelVia via) {
  JsonDocument d;
  d["op"] = "estado";
  d["fw"] = 1;
  d["nome"] = memory.userName();
  d["modo"] = nomeModo();
  d["humor"] = emotions.dormindo() ? "dormindo" : emotions.name();
  RedeSit r = redeSituacao();
  d["fundo"] = emotions.nameOf(emotions.fundo());
  d["movimento"] = gimbal.amplitude();
  d["rede"] = r == RedeSit::CONECTADA ? "conectada" : r == RedeSit::CONECTANDO ? "conectando" : "sem";
  d["ssid"] = redeSsid();
  d["ip"] = redeConectada() ? WiFi.localIP().toString() : String("");
  d["rssi"] = redeConectada() ? WiFi.RSSI() : 0;
  d["chave"] = ponte.configurada();
  d["ponte"] = ponte.pronta();
  d["jogo"] = jogosNome();
  d["ocupada"] = reuniao.ativa || pomo.ativo() || jogosAtivo();  // o app não puxa conversa agora
  d["volume"] = audioVolume();
  d["brilho"] = brilho();
  d["galo"] = despertadorCantando();
  d["audio"] = audioSpkOk() && audioMicOk();
  d["escuta"] = vozEscutaContinua();
  d["gestos"] = gestoAtivo();
  d["gesto"] = gestoUltimo();
  d["seguir"] = seguidor.ligado();
  d["seguindo"] = seguidor.seguindo();
  d["invx"] = seguidor.invX();
  d["invy"] = seguidor.invY();
  d["portal"] = portalAberto();
  mandar(d, via);
}

static void listarRedes(int n, PainelVia via) {
  JsonDocument d;
  d["op"] = "redes";
  portalListar(d["redes"].to<JsonArray>(), n);
  mandar(d, via);
}

static void tratar(const String& json, PainelVia via) {
  JsonDocument c;
  if (deserializeJson(c, json)) return;
  unsigned long ate = millis() + OUVINTE_MS;
  if (via == PainelVia::USB) { usbAte = ate; usbOuve = true; } else { ponteAte = ate; ponteOuve = true; }

  String op = (const char*)(c["op"] | "");
  JsonDocument r;
  r["op"] = "feito";
  r["de"] = op;
  if (op == "estado") { estado(via); jogosContar(); return; }
  if (op == "tela") {  // sem resposta: o que volta é a imagem
    telaVista = c["v"] | true;
    telaAte = millis() + TELA_PEDIDO_MS;
    if (c["nova"] | false) telaChave = true;
    return;
  }
  if (op == "redes") {
    redeVarrer();
    varrendo = true;
    varreduraVia = via;
    return;
  }
  if (op == "wifi") {
    String ssid = (const char*)(c["ssid"] | ""), senha = (const char*)(c["senha"] | "");
    if (via != PainelVia::USB) r["erro"] = "so_usb";
    else if (ssid.length() == 0 || ssid.length() > 32 || senha.length() > 63) r["erro"] = "invalido";
    else { redeTrocar(ssid, senha); trocando = true; return; }  // responde quando souber
  } else if (op == "portal") {
    if (c["abrir"] | true) portalAbrir(); else portalFechar();
  } else if (op == "fazer") {
    String cmd = (const char*)(c["cmd"] | "");
    cmd.toLowerCase();
    // processarControle não conhece "ponte": daqui não sai aprovação nem chave.
    emotions.despertar();
    // Dança pedida por música não pode balançar a tela no meio da partida.
    if (jogosNaTela() && cmd.startsWith("gesto")) {}
    else if (!processarControle(cmd)) r["erro"] = "desconhecido";
    eye.setExpression(emotions.eyeExpression());
  } else if (op == "dizer") {
    responder(String((const char*)(c["texto"] | "")));
    eye.setExpression(emotions.eyeExpression());
  } else if (op == "humor") {
    // Humor de descanso, bocejo e sonho vêm do app sozinhos: não contam como gente por perto.
    Emotion e;
    if (EmotionEngine::porNome(c["v"] | "", e)) { emotions.setFundo(e); eye.setExpression(emotions.eyeExpression()); }
    else r["erro"] = "invalido";
  } else if (op == "bocejo") {
    if (!emotions.dormindo() && !silencio()) { eye.bocejar(); gimbal.gesture(GimbalGesture::BOCEJO); }
  } else if (op == "despertador") {
    if (c["lista"].is<JsonArray>()) {
      uint32_t h[8];
      int n = 0;
      for (JsonVariant v : c["lista"].as<JsonArray>()) if (n < 7) h[n++] = v.as<uint32_t>();
      despertadorGuardar(h, n);
    }
    if (c["cala"] | false) despertadorCalar();
    if (c["toca"].is<bool>()) despertadorNoApp(c["toca"]);
    if (c["galo"].is<const char*>()) despertadorGalo(c["galo"]);
  } else if (op == "notas") {
    // Música tocando no PC. O app renova enquanto dura; se ele sumir, as notas somem sozinhas.
    eye.notas(constrain((int)(c["ms"] | 0), 0, 10000));
  } else if (op == "pipoca") {
    eye.pipoca(constrain((int)(c["ms"] | 0), 0, 10000));
  } else if (op == "enfeite") {
    // O app renova enquanto a data dura; se ele sumir, o enfeite some sozinho.
    Enfeite e;
    if (GladosEye::enfeitePorNome(c["v"] | "", e)) eye.enfeitar(e, constrain((int)(c["ms"] | 0), 0, 30000));
    else r["erro"] = "invalido";
  } else if (op == "sonho") {
    if (!eye.sonhar(c["icone"] | "nuvem", c["texto"] | "")) r["erro"] = "acordada";
  } else if (op == "movimento") {
    gimbal.amplitude(c["v"] | 1);
    gimbal.gesture(GimbalGesture::PROCURAR);
    gravarDepois();
  } else if (op == "seguir") {
    seguidor.ligar(c["v"] | seguidor.ligado());
    seguidor.inverter(c["x"] | seguidor.invX(), c["y"] | seguidor.invY());
    gravarDepois();
    estado(via);  // o app mostra na hora
  } else if (op == "som") {
    String x;
    if (!vozComandoSerial("voz bipe", x)) r["erro"] = "desconhecido";
  } else if (op == "escuta") {
    vozMudarEscuta(c["v"] | false);
    gravarDepois();
  } else if (op == "volume") {
    audioFixarVolume(c["v"] | audioVolume());
    gravarDepois();
  } else if (op == "brilho") {
    mudarBrilho(c["v"] | brilho());
    gravarDepois();
  } else {
    r["erro"] = "desconhecido";
  }
  mandar(r, via);
}

void painelReceber(const char* json, PainelVia via) {
  if (nFila == FILA) return;
  fila[nFila] = json;
  vias[nFila++] = via;
}

void painelDespertei() {
  JsonDocument d;
  d["op"] = "despertei";
  avisar(d);
}

static void telaTick(unsigned long agora) {
  static uint8_t antes[tela::TAM], q[tela::CABECALHO + tela::MAX + tela::HMAC];
  if (!telaVista) return;
  if ((long)(agora - telaAte) > 0) { telaVista = false; telaChave = true; return; }
  const bool wifi = ponte.pronta();
  // Pelo cabo vai em texto, junto do log: menos quadros, para não segurar o olho.
  if (agora - telaUltima < (wifi ? (jogosPong() ? TELA_WIFI_MS / 2 : TELA_WIFI_MS) : TELA_USB_MS) || (wifi && !vozPodeReceber())) return;
  const uint8_t* fb = display.getBuffer();
  if (!fb) return;
  const bool chave = telaChave || agora - telaChaveEm > TELA_CHAVE_MS;  // também diz "estou aqui"
  if (!chave && !memcmp(fb, antes, tela::TAM)) return;
  telaUltima = agora;
  telaSeq++;
  q[0] = tela::TIPO;
  for (int i = 0; i < 4; i++) q[1 + i] = telaSeq >> (24 - 8 * i);
  q[5] = chave;
  size_t n = tela::CABECALHO + tela::comprimir(fb, chave ? nullptr : antes, q + tela::CABECALHO);
  bool foi = false;
  if (wifi) {
    foi = ponte.hmacBruto(q, n, q + n) && ponte.enviarBinario(q, n + tela::HMAC);
  } else {
    static unsigned char b64[4 * ((tela::CABECALHO + tela::MAX + 2) / 3) + 1];
    size_t m = 0;
    if (mbedtls_base64_encode(b64, sizeof b64, &m, q, n) == 0) { Serial.print(F("@tela ")); Serial.write(b64, m); Serial.println(); foi = true; }
  }
  // Não chegou: o próximo vai inteiro.
  telaChave = !foi;
  if (chave && foi) telaChaveEm = agora;
  memcpy(antes, fb, tela::TAM);
}

void painelTick(unsigned long agora) {
  telaTick(agora);
  if (usbOuve && (long)(agora - usbAte) > 0) usbOuve = false;
  if (ponteOuve && (long)(agora - ponteAte) > 0) ponteOuve = false;

  if (nFila) {
    String j = fila[0];
    PainelVia v = vias[0];
    for (int i = 1; i < nFila; i++) { fila[i - 1] = fila[i]; vias[i - 1] = vias[i]; }
    fila[--nFila] = "";
    tratar(j, v);
  }
  if (varrendo) {
    int n = redeVarredura();
    if (n >= 0) { varrendo = false; listarRedes(n, varreduraVia); }
  }
  if (trocando && !redeTestando()) {
    trocando = false;
    JsonDocument d;
    d["op"] = "feito";
    d["de"] = "wifi";
    if (*redeErro()) d["erro"] = redeErro();
    mandar(d, PainelVia::USB);  // o teste dura o mesmo que a escuta: responde a quem pediu
  }
  static bool seguia = false;
  if (seguia != seguidor.seguindo()) {
    seguia = !seguia;
    if (usbOuve) estado(PainelVia::USB);
    if (ponteOuve) estado(PainelVia::PONTE);
  }
  if (gravarPendente && (long)(agora - gravarEm) > 0) {
    gravarPendente = false;
    Preferences p;
    p.begin("painel", false);
    p.putInt("volume", audioVolume());
    p.putInt("brilho", brilho());
    p.putInt("mov", gimbal.amplitude());
    p.putBool("escuta", vozEscutaContinua());
    p.putBool("seguir", seguidor.ligado());
    p.putBool("invx", seguidor.invX());
    p.putBool("invy", seguidor.invY());
    p.end();
  }
}

void painelFala(const String& texto) {
  if (!usbOuve && !ponteOuve) return;
  JsonDocument d;
  d["op"] = "fala";
  d["texto"] = texto;
  avisar(d);
}

void painelSusto() {
  if (!usbOuve && !ponteOuve) return;
  JsonDocument d;
  d["op"] = "susto";
  avisar(d);
}

bool painelOuvido() { return usbOuve || ponteOuve; }
void painelMesa(const String& json) {
  JsonDocument d;
  if (!painelOuvido() || deserializeJson(d, json)) return;
  d["op"] = "mesa";
  avisar(d);
}

void painelJogo(const char* jogo, const char* ev) {
  if (!usbOuve && !ponteOuve) return;
  JsonDocument d;
  d["op"] = "jogo";
  d["jogo"] = jogo;
  d["ev"] = ev;
  avisar(d);
}

void painelGesto(const char* nome) {
  if (!usbOuve && !ponteOuve) return;
  JsonDocument d;
  d["op"] = "gesto";
  d["nome"] = nome;
  avisar(d);
}
