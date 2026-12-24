// voz_cliente.cpp — junta microfone, VAD, sessões assinadas e alto-falante.
// As regras (VAD, quadros, sessões) estão em headers puros testados no PC:
// vad.h, voz_proto.h e voz_sessao.h.
#include "voz_cliente.h"
#include <ArduinoJson.h>
#include <esp_system.h>
#include "app.h"
#include "audio.h"
#include "fala.h"

static VozTransporte transporte;
static vozsessao::RecepcaoFala recepcao;

void vozLigar(const VozTransporte& t) { transporte = t; }

// ---------- microfone ----------
#if AUDIO_TEM_MIC
static const unsigned long PENSANDO_MAX_MS = 75000;  // a ponte dá até 60 s ao STT
static const unsigned long ECO_MS = 400;  // a sala ainda devolve a voz dela

static vozsessao::Escuta escuta;
static char ultimaSessao[vozproto::SESSAO_MAX + 1] = {0};
static unsigned long pensandoDesde = 0;
static unsigned long surdaAte = 0;

static void novaSessao(char saida[14]) {
  uint8_t r[6];
  esp_fill_random(r, sizeof r);
  vozproto::nomeSessao(r, saida);
}

static void fecharMic() {
  escuta.parar();
  audioMicAbrir(false);
}

static void tratar(vozsessao::Escuta::Ev e, unsigned long agora) {
  using Ev = vozsessao::Escuta::Ev;
  if (e == Ev::NADA) return;
  if (e == Ev::COMECOU) { Serial.println(F("[voz] ouvindo fala...")); return; }
  if (e == Ev::TERMINOU) {
    strcpy(ultimaSessao, escuta.sessao());
    pensandoDesde = agora ? agora : 1;
    Serial.println(String("[voz] fala enviada: ") + escuta.quadros() + " quadros.");
  } else if (e == Ev::NADA_OUVIDO) {
    // O pico ajuda a achar pino errado: perto de 0, o microfone não está falando com a placa.
    Serial.println(String("[voz] nao ouvi nada (pico ") + String(escuta.vad.pico(), 0) + ", piso " +
                   String(escuta.vad.piso(), 0) + ").");
  } else {
    Serial.println(F("[voz] a ponte caiu no meio da fala; sessao descartada."));
  }
  if (escuta.estado() == vozsessao::Escuta::Estado::PARADA) audioMicAbrir(false);
}

static void micTick(unsigned long agora) {
  using Estado = vozsessao::Escuta::Estado;
  bool pronta = transporte.ok();
#if VOZ_ESCUTA_CONTINUA
  // Reunião = microfone fechado, mesmo na escuta contínua.
  bool quer = pronta && !silencio();
  if (quer && escuta.estado() == Estado::PARADA) { audioMicLimpar(); escuta.armar(true); audioMicAbrir(true); }
  if (!quer && escuta.continua() && escuta.estado() == Estado::ESPERANDO) fecharMic();
#endif
  if (escuta.estado() == Estado::PARADA) return;
  if (!pronta) {
    Serial.println(F("[voz] ponte desconectada; microfone fechado."));
    fecharMic();
    return;
  }
  // Enquanto ela fala, o microfone ouviria a própria voz.
  if (vozFalando()) {
    surdaAte = agora + ECO_MS;
    if (escuta.estado() == Estado::ENVIANDO) tratar(escuta.terminarJa(transporte), agora);
  }
  if ((long)(surdaAte - agora) > 0) { audioMicLimpar(); return; }
  static int16_t pcm[vad::AMOSTRAS];
  for (int i = 0; i < 10 && audioMicDisponivel() >= vad::AMOSTRAS; i++) {
    audioMicLer(pcm, vad::AMOSTRAS);
    tratar(escuta.quadro(transporte, pcm, novaSessao), agora);
    if (escuta.estado() == Estado::PARADA) return;
  }
}

bool vozOuvir() {
  using Estado = vozsessao::Escuta::Estado;
  if (!audioMicOk()) return false;
  if (!transporte.ok()) { falar("Eu até ouviria. Mas a ponte não está conectada."); return true; }
  if (escuta.estado() == Estado::ENVIANDO) { tratar(escuta.terminarJa(transporte), millis()); return true; }
  if (escuta.estado() == Estado::ESPERANDO && !escuta.continua()) {
    fecharMic();
    Serial.println(F("[voz] microfone fechado."));
    return true;
  }
  if (vozFalando()) { vozPararFala(); surdaAte = millis() + ECO_MS; }
  audioMicLimpar();
  escuta.armar(false);
  audioMicAbrir(true);
  pensandoDesde = 0;
  // Só no Serial: em voz alta entraria no microfone.
  Serial.println(String("[voz] ") + GLADOS_DIZ(G_OUVINDO));
  return true;
}

VozEstado vozEstado() {
  using Estado = vozsessao::Escuta::Estado;
  if (escuta.estado() == Estado::ENVIANDO) return VozEstado::ENVIANDO;
  if (pensandoDesde) return VozEstado::PENSANDO;
  // Escuta contínua não conta como "ouvindo": o rosto ficaria assim o dia todo.
  if (escuta.estado() == Estado::ESPERANDO && !escuta.continua()) return VozEstado::OUVINDO;
  return VozEstado::PARADA;
}
#else
bool vozOuvir() { return false; }
VozEstado vozEstado() { return VozEstado::PARADA; }
#endif

// ---------- fala da ponte ----------
bool vozFalando() { return recepcao.aberta() || audioTocando(); }

void vozPararFala() {
  recepcao.abandonar();
  audioParar();
}

bool vozPodeReceber() { return !recepcao.aberta() || audioEspaco() >= vozproto::AMOSTRAS_QUADRO; }

void vozAoReceberBinario(const uint8_t* buf, size_t n) {
  static int16_t pcm[vozproto::AMOSTRAS_QUADRO];
  size_t amostras = 0;
  if (!recepcao.aberta()) return;  // sessão calada, descartada ou nunca anunciada
  vozproto::Erro e = recepcao.quadro(buf, n, transporte.hmac, pcm, amostras, millis());
  if (e != vozproto::Erro::OK) {
    Serial.println(String("[voz] fala da ponte descartada: quadro com erro de ") + vozproto::nomeErro(e) + ".");
    audioParar();
    return;
  }
  audioTocar(pcm, amostras);
}

bool vozAoReceberJson(const char* tipo, const char* corpo) {
  bool texto = !strcmp(tipo, "voz.texto"), inicio = !strcmp(tipo, "fala.inicio"), fim = !strcmp(tipo, "fala.fim");
  if (!texto && !inicio && !fim) return false;
  JsonDocument c;
  if (deserializeJson(c, corpo)) return true;
  const char* sessao = c["sessao"] | "";
  if (texto) {
#if AUDIO_TEM_MIC
    if (strcmp(sessao, ultimaSessao)) return true;  // resposta de uma escuta velha
    pensandoDesde = 0;
#endif
    const char* ouvido = c["texto"] | "";
    if (*ouvido) Serial.println(String("[voz] ouvi: ") + ouvido);
#if VOZ_ESCUTA_CONTINUA
    // Texto vazio aqui é conversa de fundo: comentar cada uma seria um inferno.
#else
    else falar(GLADOS_DIZ(G_NAO_ENTENDI_AUDIO));
#endif
  } else if (inicio) {
#if AUDIO_TEM_MIC
    pensandoDesde = 0;
    // Quem está falando com ela tem a vez: o áudio atropelaria o microfone.
    if (!escuta.continua() && escuta.estado() != vozsessao::Escuta::Estado::PARADA) return true;
#endif
    // Sem alto-falante ou em reunião fica só o texto, no tempo dele.
    if (!audioSpkOk() || silencio()) return true;
    if (!recepcao.iniciar(sessao, c["taxa"] | 0L, millis()))
      Serial.println(F("[voz] fala.inicio invalido; fica so o texto."));
  } else if (recepcao.terminar(sessao)) {
    audioFimDaFala();
  }
  return true;
}

void vozAoDesconectar() {
  if (recepcao.aberta()) { recepcao.abandonar(); audioFimDaFala(); }
#if AUDIO_TEM_MIC
  pensandoDesde = 0;
#endif
}

// ---------- ciclo ----------
void vozBegin() {
#if AUDIO_TEM_MIC && VOZ_ESCUTA_CONTINUA
  if (audioMicOk()) Serial.println(F("[voz] ATENCAO: escuta continua ligada (VOZ_ESCUTA_CONTINUA). O microfone fica aberto."));
#endif
}

void vozTick(unsigned long) {
  // Relógio próprio: o `agora` do loop é mais velho que os millis() já usados nesta volta.
  unsigned long agora = millis();
  if (recepcao.expirou(agora)) {
    Serial.println(F("[voz] a ponte parou de mandar audio no meio da fala."));
    audioFimDaFala();
  }
#if AUDIO_TEM_MIC
  if (audioMicOk()) micTick(agora);
  if (pensandoDesde && agora - pensandoDesde > PENSANDO_MAX_MS) pensandoDesde = 0;
#endif
  falaTick(agora);
}

// ---------- Serial ----------
bool vozComandoSerial(const String& linha, String& resposta) {
  if (linha == "voz") {
    resposta = String("Voz: microfone ") + (audioMicOk() ? "ok" : "desligado") + ", alto-falante " +
               (audioSpkOk() ? "ok" : "desligado") + ", ponte " + (transporte.ok() ? "pronta" : "fora") +
               ", escuta continua " + (VOZ_ESCUTA_CONTINUA ? "LIGADA" : "desligada") +
               ". Amostras perdidas: mic " + audioMicPerdidas() + ", alto-falante " + audioSpkPerdidas() + ".";
    return true;
  }
  if (linha == "voz bipe") {
    if (!audioSpkOk()) { resposta = "Sem alto-falante configurado. Veja docs/VOZ.md."; return true; }
    static int16_t bloco[vad::AMOSTRAS];
    for (int b = 0; b < 20; b++) {  // 400 ms de 880 Hz
      for (int i = 0; i < (int)vad::AMOSTRAS; i++)
        bloco[i] = (int16_t)(8000.0f * sinf(6.2831853f * 880.0f * (b * (int)vad::AMOSTRAS + i) / 16000.0f));
      if (!audioTocar(bloco, vad::AMOSTRAS)) break;
    }
    audioFimDaFala();
    resposta = "Bipe de 880 Hz. Nada nos ouvidos? Confira BCLK, LRC e DIN.";
    return true;
  }
  return false;
}
