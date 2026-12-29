// audio.cpp — captura e reprodução I2S com o driver legado (core 2.0.17, ESP-IDF 4.4).
// NÃO testado em placa. Pinos do diagrama da LAFVIN, em config.h.
//
// Tudo anda em quadros estéreo de 32 bits: é o que microfones tipo INMP441 pedem, e
// amplificadores tipo MAX98357A aceitam. O mic lê um canal só; o alto-falante recebe
// a mesma amostra nos dois.
#include "audio.h"
#include <Arduino.h>
#include "config.h"
#include "audio_buffer.h"
#include "audio_pinos.h"

static volatile int volume = AUDIO_VOLUME;

#if AUDIO_TEM_MIC || AUDIO_TEM_SPK
#include <driver/i2s.h>

static const int BLOCO = 320;  // 20 ms
static const i2s_port_t PORTA_MIC = I2S_NUM_0;
static const i2s_port_t PORTA_SPK = AUDIO_I2S_DUPLEX ? I2S_NUM_0 : I2S_NUM_1;

static bool micOk = false, spkOk = false;
static volatile bool micAberto = false, tocando = false, fimPedido = false;
static volatile float nivelMic = 0, nivelSpk = 0;
static volatile uint32_t micPerdidas = 0;
static uint32_t spkPerdidas = 0;
static float nivel = 0;

// ---------- portas ----------
// O relógio só anda enquanto alguém usa a porta (em full-duplex são dois).
static SemaphoreHandle_t trava = nullptr;
static uint8_t usando[2] = {0, 0};

static void usar(i2s_port_t porta, uint8_t quem, bool sim) {
  xSemaphoreTake(trava, portMAX_DELAY);
  uint8_t antes = usando[porta];
  usando[porta] = sim ? (antes | quem) : (antes & ~quem);
  if (!antes && usando[porta]) { i2s_zero_dma_buffer(porta); i2s_start(porta); }
  if (antes && !usando[porta]) i2s_stop(porta);
  xSemaphoreGive(trava);
}

static bool instalar(i2s_port_t porta, int modo, int bclk, int ws, int saida, int entrada) {
  i2s_config_t c = {};
  c.mode = (i2s_mode_t)(I2S_MODE_MASTER | modo);
  c.sample_rate = 16000;
  c.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  c.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  c.dma_buf_count = 4;
  c.dma_buf_len = BLOCO;
  c.tx_desc_auto_clear = true;  // sem dados = silêncio, não repete o último bloco
  if (i2s_driver_install(porta, &c, 0, nullptr) != ESP_OK) return false;
  i2s_pin_config_t p = {};
  p.mck_io_num = I2S_PIN_NO_CHANGE;
  p.bck_io_num = bclk;
  p.ws_io_num = ws;
  p.data_out_num = saida < 0 ? I2S_PIN_NO_CHANGE : saida;
  p.data_in_num = entrada < 0 ? I2S_PIN_NO_CHANGE : entrada;
  if (i2s_set_pin(porta, &p) != ESP_OK) { i2s_driver_uninstall(porta); return false; }
  i2s_stop(porta);
  return true;
}

// ---------- microfone ----------
#if AUDIO_TEM_MIC
static audiobuf::BufferCircular<AUDIO_MIC_BUFFER> bufMic;

static void tarefaMic(void*) {
  static int32_t cru[BLOCO * 2];
  static int16_t pcm[BLOCO];
  static audiobuf::PassaAltas filtro;
  bool ligado = false, novo = true;
  int pular = 0;
  for (;;) {
    if (!micAberto) {
      if (ligado) { usar(PORTA_MIC, 1, false); ligado = false; nivelMic = 0; }
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }
    if (!ligado) { usar(PORTA_MIC, 1, true); ligado = true; novo = true; pular = 5; }  // 4 blocos velhos do DMA + partida
    size_t lidos = 0;
    if (i2s_read(PORTA_MIC, cru, sizeof cru, &lidos, pdMS_TO_TICKS(100)) != ESP_OK) { vTaskDelay(1); continue; }
    if (pular > 0) { pular--; continue; }
    size_t n = lidos / 8;
    const float escala = 1.0f / (float)(1L << AUDIO_MIC_DESLOC);
    for (size_t i = 0; i < n; i++) {
      float x = (float)cru[2 * i + AUDIO_MIC_CANAL_DIREITO] * escala;
      if (novo) { filtro.comecar(x); novo = false; }
      x = filtro.passo(x);
      pcm[i] = x > 32767 ? 32767 : (x < -32768 ? -32768 : (int16_t)x);
    }
    if (!n || !micAberto) continue;
    nivelMic = audiobuf::nivelDeRms(audiobuf::rms(pcm, n));
    size_t foi = bufMic.escrever(pcm, n);
    if (foi < n) micPerdidas = micPerdidas + (uint32_t)(n - foi);
  }
}
#endif

// ---------- alto-falante ----------
#if AUDIO_TEM_SPK
static audiobuf::BufferCircular<AUDIO_SPK_BUFFER> bufSpk;
static const size_t FOLGA = 3200;  // 200 ms antes de começar, para a rede não picotar

static void tarefaSpk(void*) {
  static int16_t pcm[BLOCO];
  static int32_t cru[BLOCO * 2];
  bool ligado = false;
  int quieto = 0;  // blocos de silêncio desde a última amostra
  for (;;) {
    size_t ha = bufSpk.usado();
    if (!tocando) {
      if (ha && (ha >= FOLGA || fimPedido)) {
        if (!ligado) { usar(PORTA_SPK, 2, true); ligado = true; }
        tocando = true;
        quieto = 0;
      } else if (!ligado) {
        vTaskDelay(pdMS_TO_TICKS(10));
        continue;
      }
    }
    size_t n = tocando ? bufSpk.ler(pcm, BLOCO) : 0;
    const int vol = volume;
    nivelSpk = n ? audiobuf::nivelDeRms(audiobuf::rms(pcm, n)) * (vol / 100.0f) : 0;
    for (size_t i = 0; i < (size_t)BLOCO; i++) {
      int32_t v = i < n ? ((int32_t)pcm[i] * vol / 100) * 65536 : 0;
      cru[2 * i] = cru[2 * i + 1] = v;
    }
    size_t foi = 0;
    i2s_write(PORTA_SPK, cru, sizeof cru, &foi, pdMS_TO_TICKS(200));
    if (n) { quieto = 0; continue; }
    // 5 blocos vazios esvaziam o DMA (4 x 20 ms): aí a fala acabou de verdade nos ouvidos.
    if (++quieto == 5) tocando = false;
    if (quieto >= 25 && !tocando) { usar(PORTA_SPK, 2, false); ligado = false; quieto = 0; }
  }
}
#endif

// ---------- início ----------
void audioBegin() {
  static const int pinos[] = {
#if AUDIO_TEM_MIC
      AUDIO_MIC_SCK_PIN, AUDIO_MIC_WS_PIN, AUDIO_MIC_SD_PIN,
#endif
#if AUDIO_TEM_SPK && !AUDIO_I2S_DUPLEX
      AUDIO_SPK_BCLK_PIN, AUDIO_SPK_LRC_PIN,
#endif
#if AUDIO_TEM_SPK
      AUDIO_SPK_DIN_PIN,
#endif
  };
  static const int outros[] = {OLED_SDA_PIN,    OLED_SCL_PIN,    SERVO_PAN_PIN,  SERVO_TILT_PIN,  BUTTON_PIN,
                               GESTURE_SDA_PIN, GESTURE_SCL_PIN, BUTTON_UP_PIN, BUTTON_DOWN_PIN, RGB_LED_PIN};
  int ruim = audiopinos::conflito(pinos, sizeof pinos / sizeof *pinos, outros, sizeof outros / sizeof *outros);
  if (ruim >= 0) {
    Serial.print(F("Audio: desligado. Conflito no GPIO "));
    Serial.print(ruim);
    Serial.println(F(" (repetido, reservado ou ja usado por OLED/servo/botao). Veja docs/VOZ.md."));
    return;
  }
  trava = xSemaphoreCreateMutex();
  if (!trava) return;
#if AUDIO_I2S_DUPLEX
  micOk = instalar(PORTA_MIC, I2S_MODE_RX | (AUDIO_TEM_SPK ? I2S_MODE_TX : 0), AUDIO_MIC_SCK_PIN, AUDIO_MIC_WS_PIN,
                   AUDIO_SPK_DIN_PIN, AUDIO_MIC_SD_PIN);
  spkOk = micOk && AUDIO_TEM_SPK;
#else
#if AUDIO_TEM_MIC
  micOk = instalar(PORTA_MIC, I2S_MODE_RX, AUDIO_MIC_SCK_PIN, AUDIO_MIC_WS_PIN, -1, AUDIO_MIC_SD_PIN);
#endif
#if AUDIO_TEM_SPK
  spkOk = instalar(PORTA_SPK, I2S_MODE_TX, AUDIO_SPK_BCLK_PIN, AUDIO_SPK_LRC_PIN, AUDIO_SPK_DIN_PIN, -1);
#endif
#endif
#if AUDIO_TEM_MIC
  if (micOk) micOk = xTaskCreatePinnedToCore(tarefaMic, "mic", 3072, nullptr, 5, nullptr, 0) == pdPASS;
#endif
#if AUDIO_TEM_SPK
  if (spkOk) spkOk = xTaskCreatePinnedToCore(tarefaSpk, "spk", 3072, nullptr, 5, nullptr, 0) == pdPASS;
#endif
  Serial.print(F("Audio: microfone "));
  Serial.print(micOk ? F("ok") : F("desligado"));
  Serial.print(F(", alto-falante "));
  Serial.println(spkOk ? F("ok.") : F("desligado."));
}

void audioTick(unsigned long agora) {
  static unsigned long proximo = 0;
  if (agora < proximo) return;
  proximo = agora + 20;
  // Sobe na hora e desce macio: a pupila não treme entre sílabas.
  float alvo = tocando ? nivelSpk : (micAberto ? nivelMic : 0);
  nivel = alvo > nivel ? alvo : nivel * 0.85f + alvo * 0.15f;
  if (nivel < 0.01f) nivel = 0;
}

float audioNivel() { return nivel; }
bool audioMicOk() { return micOk; }
bool audioSpkOk() { return spkOk; }

#else  // sem nenhum pino

void audioBegin() { Serial.println(F("Audio: desligado (pinos I2S em -1 no config.h; veja docs/VOZ.md).")); }
void audioTick(unsigned long agora) { (void)agora; }
float audioNivel() { return 0.0f; }
bool audioMicOk() { return false; }
bool audioSpkOk() { return false; }
#endif

int audioVolume() { return volume; }
void audioMudarVolume(int passo) { audioFixarVolume(volume + passo); }
void audioFixarVolume(int v) {
  volume = v < 0 ? 0 : v > 100 ? 100 : v;
}

#if AUDIO_TEM_MIC
void audioMicAbrir(bool aberto) { micAberto = aberto && micOk; }
size_t audioMicLer(int16_t* pcm, size_t n) { return bufMic.ler(pcm, n); }
size_t audioMicDisponivel() { return bufMic.usado(); }
void audioMicLimpar() { bufMic.limpar(); }
uint32_t audioMicPerdidas() { return micPerdidas; }
#else
void audioMicAbrir(bool) {}
size_t audioMicLer(int16_t*, size_t) { return 0; }
size_t audioMicDisponivel() { return 0; }
void audioMicLimpar() {}
uint32_t audioMicPerdidas() { return 0; }
#endif

#if AUDIO_TEM_SPK
size_t audioEspaco() { return spkOk ? bufSpk.espaco() : 0; }
bool audioTocar(const int16_t* pcm, size_t n) {
  if (!spkOk) return false;
  if (bufSpk.espaco() < n) { spkPerdidas += n; return false; }
  fimPedido = false;
  bufSpk.escrever(pcm, n);
  return true;
}
void audioFimDaFala() { fimPedido = true; }
void audioParar() { bufSpk.descartar(); fimPedido = true; }
bool audioTocando() { return tocando || (spkOk && fimPedido && bufSpk.usado()); }
uint32_t audioSpkPerdidas() { return spkPerdidas; }
#else
size_t audioEspaco() { return 0; }
bool audioTocar(const int16_t*, size_t) { return false; }
void audioFimDaFala() {}
void audioParar() {}
bool audioTocando() { return false; }
uint32_t audioSpkPerdidas() { return 0; }
#endif
