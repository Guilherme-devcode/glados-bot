#pragma once
// voz_proto.h — quadro binário de áudio do contrato 5.1. Puro, testado no PC com o
// mesmo vetor da ponte (tests/host/vetores/voz.json).
//
//   [tipo 1: 1=mic, 2=fala][seq 4, big-endian][PCM s16le mono 16 kHz, 2..1280 bytes][HMAC-SHA256 32]
//   HMAC sobre tipo || seq || pcm || sessao (ASCII), com a chave do pareamento.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "ponte_proto.h"

namespace vozproto {

constexpr uint8_t TIPO_MIC = 1, TIPO_FALA = 2;
constexpr size_t CAB = 5, PCM_MAX = 1280, MAC = 32, SESSAO_MAX = 16;
constexpr size_t QUADRO_MAX = CAB + PCM_MAX + MAC;
constexpr size_t RASCUNHO = CAB + PCM_MAX + SESSAO_MAX;
constexpr size_t AMOSTRAS_QUADRO = PCM_MAX / 2;  // 40 ms
constexpr int TAXA = 16000;

/** HMAC-SHA256 com a chave do pareamento (mbedtls na placa, OpenSSL no teste). */
typedef bool (*FnHmac)(const uint8_t* dados, size_t n, uint8_t saida[32]);

enum class Erro { OK, SEM_SESSAO, TAMANHO, TIPO, SEQ, ASSINATURA };

inline const char* nomeErro(Erro e) {
  switch (e) {
    case Erro::OK: return "ok";
    case Erro::SEM_SESSAO: return "sem sessao";
    case Erro::TAMANHO: return "tamanho";
    case Erro::TIPO: return "tipo";
    case Erro::SEQ: return "ordem";
    default: return "assinatura";
  }
}

/** ^[a-z0-9-]{1,16}$ */
inline bool sessaoValida(const char* s) {
  if (!s) return false;
  size_t n = 0;
  for (; s[n]; n++) {
    char c = s[n];
    if (n >= SESSAO_MAX || !((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
  }
  return n > 0;
}

/** "v" + 12 dígitos hex dos 6 bytes sorteados. saida precisa de 14 posições. */
inline void nomeSessao(const uint8_t r[6], char saida[14]) {
  static const char* d = "0123456789abcdef";
  saida[0] = 'v';
  for (int i = 0; i < 6; i++) { saida[1 + 2 * i] = d[r[i] >> 4]; saida[2 + 2 * i] = d[r[i] & 15]; }
  saida[13] = 0;
}

/**
 * Fecha um quadro cujo PCM já está em q + CAB. q tem QUADRO_MAX bytes: a sessão é
 * escrita por um instante no lugar do HMAC, para assinar sem outra cópia.
 * Devolve o tamanho total, ou 0 se algo não vale.
 */
inline size_t fechar(uint8_t* q, uint8_t tipo, uint32_t seq, size_t nPcm, const char* sessao, FnHmac hmac) {
  if (nPcm == 0 || nPcm > PCM_MAX || (nPcm & 1) || !hmac || !sessaoValida(sessao)) return 0;
  q[0] = tipo;
  q[1] = (uint8_t)(seq >> 24); q[2] = (uint8_t)(seq >> 16); q[3] = (uint8_t)(seq >> 8); q[4] = (uint8_t)seq;
  size_t ns = strlen(sessao);
  memcpy(q + CAB + nPcm, sessao, ns);
  uint8_t mac[MAC];
  if (!hmac(q, CAB + nPcm + ns, mac)) return 0;
  memcpy(q + CAB + nPcm, mac, MAC);
  return CAB + nPcm + MAC;
}

/** Confere um quadro recebido. rascunho tem RASCUNHO bytes. A assinatura vem antes do conteúdo. */
inline Erro conferir(const uint8_t* q, size_t n, uint8_t tipo, uint32_t seq, const char* sessao,
                     FnHmac hmac, uint8_t* rascunho) {
  if (!hmac || !sessaoValida(sessao)) return Erro::SEM_SESSAO;
  if (n < CAB + 2 + MAC || n > QUADRO_MAX || ((n - CAB - MAC) & 1)) return Erro::TAMANHO;
  size_t corpo = n - MAC, ns = strlen(sessao);
  memcpy(rascunho, q, corpo);
  memcpy(rascunho + corpo, sessao, ns);
  uint8_t mac[MAC];
  if (!hmac(rascunho, corpo + ns, mac) || !ponteproto::iguaisConstante(mac, q + corpo, MAC)) return Erro::ASSINATURA;
  if (q[0] != tipo) return Erro::TIPO;
  uint32_t s = ((uint32_t)q[1] << 24) | ((uint32_t)q[2] << 16) | ((uint32_t)q[3] << 8) | q[4];
  return s == seq ? Erro::OK : Erro::SEQ;
}

}  // namespace vozproto
