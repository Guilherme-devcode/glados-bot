#pragma once
// voz_sessao.h — sessões de voz do contrato 5.1, sem Arduino: quem fala com a rede é
// o VozTransporte, que no firmware é a Ponte e no teste do PC é um servidor falso.
//
//   SessaoMic     robô -> ponte: voz.inicio, quadros assinados, voz.fim
//   Escuta        microfone aberto -> VAD -> SessaoMic, com pré-roll
//   RecepcaoFala  ponte -> robô: fala.inicio, quadros conferidos, fala.fim
#include <cstdio>
#include <cstdlib>
#include "vad.h"
#include "voz_proto.h"

/** Ligado à Ponte na integração (vozLigar). Todas as funções rodam no loop(). */
struct VozTransporte {
  bool (*pronta)() = nullptr;                                         // pareada, conectada e com ola.ok
  bool (*enviarJson)(const char* tipo, const char* dados) = nullptr;  // envelope assinado de sempre
  bool (*enviarBinario)(const uint8_t* buf, size_t n) = nullptr;
  vozproto::FnHmac hmac = nullptr;
  bool ok() const { return pronta && enviarJson && enviarBinario && hmac && pronta(); }
};

namespace vozsessao {

// ---------- robô -> ponte ----------
class SessaoMic {
 public:
  bool iniciar(const VozTransporte& t, const char* sessao, const char* origem) {
    aberta_ = false;
    if (!t.ok() || !vozproto::sessaoValida(sessao)) return false;
    strcpy(sessao_, sessao);
    seq_ = 0;
    nPcm_ = 0;
    char j[96];
    snprintf(j, sizeof j, "{\"sessao\":\"%s\",\"taxa\":%d,\"origem\":\"%s\"}", sessao_, vozproto::TAXA, origem);
    return aberta_ = t.enviarJson("voz.inicio", j);
  }

  /** Junta amostras e manda um quadro a cada 640 (40 ms). Falhou o envio = sessão perdida. */
  bool enviar(const VozTransporte& t, const int16_t* a, size_t n) {
    while (aberta_ && n) {
      size_t cabe = (vozproto::PCM_MAX - nPcm_) / 2;
      size_t k = n < cabe ? n : cabe;
      for (size_t i = 0; i < k; i++) {  // little-endian explícito
        q_[vozproto::CAB + nPcm_++] = (uint8_t)((uint16_t)a[i] & 255);
        q_[vozproto::CAB + nPcm_++] = (uint8_t)((uint16_t)a[i] >> 8);
      }
      a += k;
      n -= k;
      if (nPcm_ == vozproto::PCM_MAX && !mandar(t)) return false;
    }
    return aberta_;
  }

  bool terminar(const VozTransporte& t) {
    if (!aberta_) return false;
    if (nPcm_ && !mandar(t)) return false;
    aberta_ = false;
    char j[64];
    snprintf(j, sizeof j, "{\"sessao\":\"%s\",\"quadros\":%lu}", sessao_, (unsigned long)seq_);
    return t.enviarJson && t.enviarJson("voz.fim", j);
  }

  void abandonar() { aberta_ = false; }
  bool aberta() const { return aberta_; }
  const char* sessao() const { return sessao_; }
  uint32_t quadros() const { return seq_; }

 private:
  uint8_t q_[vozproto::QUADRO_MAX] = {0};
  size_t nPcm_ = 0;
  uint32_t seq_ = 0;
  char sessao_[vozproto::SESSAO_MAX + 1] = {0};
  bool aberta_ = false;

  bool mandar(const VozTransporte& t) {
    size_t n = t.ok() ? vozproto::fechar(q_, vozproto::TIPO_MIC, seq_, nPcm_, sessao_, t.hmac) : 0;
    nPcm_ = 0;
    if (!n || !t.enviarBinario(q_, n)) { aberta_ = false; return false; }
    seq_++;
    return true;
  }
};

// ---------- microfone -> VAD -> sessão ----------
class Escuta {
 public:
  enum class Estado { PARADA, ESPERANDO, ENVIANDO };
  enum class Ev { NADA, COMECOU, TERMINOU, NADA_OUVIDO, FALHOU };
  static constexpr int PREROLL = 30;          // 600 ms guardados antes do início: cabe o "ei" dito baixo
  static constexpr int ESPERA_QUADROS = 350;  // 7 s sem fala = desiste (só no gatilho do botão)

  vad::Vad vad;

  /** continua: não desiste por silêncio e volta a esperar depois de cada fala. */
  void armar(bool continua) {
    continua_ = continua;
    vad.zerarPico();
    recomecar();
  }

  /** Um quadro de 20 ms (vad::AMOSTRAS). novaSessao escreve um nome novo a cada chamada. */
  Ev quadro(const VozTransporte& t, const int16_t* pcm, void (*novaSessao)(char saida[14])) {
    if (estado_ == Estado::PARADA) return Ev::NADA;
    vad::Ev e = vad.quadro(pcm);
    if (estado_ == Estado::ESPERANDO) {
      guardar(pcm);
      if (e == vad::Ev::INICIO) {
        char nome[14];
        novaSessao(nome);
        if (!mic_.iniciar(t, nome, continua_ ? "wake" : "botao") || !mandarPreroll(t)) return falhou();
        estado_ = Estado::ENVIANDO;
        return Ev::COMECOU;
      }
      if (!continua_ && ++espera_ >= ESPERA_QUADROS) { parar(); return Ev::NADA_OUVIDO; }
      return Ev::NADA;
    }
    if (!mic_.enviar(t, pcm, vad::AMOSTRAS)) return falhou();
    if (e == vad::Ev::FIM || e == vad::Ev::FIM_MAX) return terminarJa(t);
    return Ev::NADA;
  }

  /** Fim pedido de fora: manda o que tem se estava enviando; senão só para. */
  Ev terminarJa(const VozTransporte& t) {
    if (estado_ != Estado::ENVIANDO) { parar(); return Ev::NADA; }
    bool ok = mic_.terminar(t);
    if (!ok) return falhou();
    if (continua_) recomecar(); else parar();
    return Ev::TERMINOU;
  }

  void parar() { mic_.abandonar(); vad.parar(); estado_ = Estado::PARADA; }

  Estado estado() const { return estado_; }
  bool continua() const { return continua_; }
  const char* sessao() const { return mic_.sessao(); }
  uint32_t quadros() const { return mic_.quadros(); }

 private:
  SessaoMic mic_;
  Estado estado_ = Estado::PARADA;
  bool continua_ = false;
  int espera_ = 0, nPre_ = 0, prox_ = 0;
  int16_t pre_[PREROLL][vad::AMOSTRAS];

  void recomecar() { mic_.abandonar(); vad.parar(); estado_ = Estado::ESPERANDO; espera_ = nPre_ = prox_ = 0; }
  Ev falhou() { if (continua_) recomecar(); else parar(); return Ev::FALHOU; }
  void guardar(const int16_t* pcm) {
    memcpy(pre_[prox_], pcm, sizeof pre_[0]);
    prox_ = (prox_ + 1) % PREROLL;
    if (nPre_ < PREROLL) nPre_++;
  }
  bool mandarPreroll(const VozTransporte& t) {
    for (int i = 0; i < nPre_; i++)
      if (!mic_.enviar(t, pre_[(prox_ + PREROLL - nPre_ + i) % PREROLL], vad::AMOSTRAS)) return false;
    return true;
  }
};

// ---------- ponte -> robô ----------
class RecepcaoFala {
 public:
  static constexpr unsigned long SILENCIO_MAX_MS = 8000;  // ponte sumiu no meio da fala

  bool iniciar(const char* sessao, long taxa, unsigned long agora) {
    aberta_ = false;
    if (taxa != vozproto::TAXA || !vozproto::sessaoValida(sessao)) return false;
    strcpy(sessao_, sessao);
    seq_ = 0;
    ultimo_ = agora;
    return aberta_ = true;
  }

  /** Confere e copia o PCM (até AMOSTRAS_QUADRO). Qualquer erro descarta a sessão inteira. */
  vozproto::Erro quadro(const uint8_t* b, size_t n, vozproto::FnHmac hmac, int16_t* pcm, size_t& amostras,
                        unsigned long agora) {
    amostras = 0;
    if (!aberta_) return vozproto::Erro::SEM_SESSAO;
    vozproto::Erro e = vozproto::conferir(b, n, vozproto::TIPO_FALA, seq_, sessao_, hmac, rascunho_);
    if (e != vozproto::Erro::OK) { aberta_ = false; return e; }
    seq_++;
    ultimo_ = agora;
    amostras = (n - vozproto::CAB - vozproto::MAC) / 2;
    const uint8_t* p = b + vozproto::CAB;
    for (size_t i = 0; i < amostras; i++) pcm[i] = (int16_t)(p[2 * i] | (p[2 * i + 1] << 8));
    return e;
  }

  bool terminar(const char* sessao) {
    if (!aberta_ || !sessao || strcmp(sessao, sessao_)) return false;
    aberta_ = false;
    return true;
  }
  /** true uma vez, se a ponte parou de mandar sem fala.fim. */
  bool expirou(unsigned long agora) {
    if (!aberta_ || (long)(agora - ultimo_) < (long)SILENCIO_MAX_MS) return false;
    aberta_ = false;
    return true;
  }
  void abandonar() { aberta_ = false; }
  bool aberta() const { return aberta_; }
  uint32_t quadros() const { return seq_; }

 private:
  uint8_t rascunho_[vozproto::RASCUNHO];
  char sessao_[vozproto::SESSAO_MAX + 1] = {0};
  uint32_t seq_ = 0;
  unsigned long ultimo_ = 0;
  bool aberta_ = false;
};

}  // namespace vozsessao
