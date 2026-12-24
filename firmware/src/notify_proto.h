#pragma once
// notify_proto.h — parte pura do POST /notify (testada no PC em
// tests/host/notify_test.cpp): leitor da requisição HTTP e verificador.
//
//   POST /notify
//   X-Glados-Ts: <epoch em segundos>
//   X-Glados-Nonce: <16 a 64 caracteres, nunca repetido>
//   X-Glados-Hmac: <64 hex>
//   Content-Length: <= 512
//
//   {"icon":"foguete","text":"deploy ok","say":true,"meeting":30}
//
// hmac = HMAC-SHA256(chave da ponte, texto assinado do ponte_proto.h com
// v = 1, tipo = "notify" e dados = o corpo, byte a byte).
//
// Tudo em buffers fixos: quem não tem a chave não consegue gastar memória.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include "ponte_proto.h"

namespace notify {

constexpr size_t CORPO_MAX = 512;
constexpr size_t CABECALHO_MAX = 2048;  // soma de todas as linhas

// ---------- leitor HTTP ----------
struct Requisicao {
  enum class Estado : uint8_t { LINHA, CABECALHO, CORPO, PRONTA };

  char metodo[8] = "";
  char caminho[24] = "";
  char ts[24] = "";
  char nonce[65] = "";
  char hmac[65] = "";
  char corpo[CORPO_MAX + 1] = "";
  size_t tamCorpo = 0;
  /** 0 = tudo certo até aqui; senão, o status HTTP a responder já. */
  int erro = 0;

  void limpar() { *this = Requisicao(); }
  bool pronta() const { return estado_ == Estado::PRONTA; }

  /** Entrega um byte. Devolve true quando já dá para responder. */
  bool alimentar(char c) {
    if (estado_ == Estado::PRONTA) return true;
    if (estado_ == Estado::CORPO) {
      corpo[tamCorpo++] = c;
      if (tamCorpo == esperado_) { corpo[tamCorpo] = 0; estado_ = Estado::PRONTA; }
      return pronta();
    }
    if (++lidos_ > CABECALHO_MAX) return falhar(431);
    if (c == '\r') return false;
    if (c != '\n') {
      if (n_ < sizeof linha_ - 1) linha_[n_++] = c;
      else cortada_ = true;
      return false;
    }
    linha_[n_] = 0;
    bool r = fimDeLinha();
    n_ = 0;
    cortada_ = false;
    return r;
  }

 private:
  Estado estado_ = Estado::LINHA;
  char linha_[160] = "";
  size_t n_ = 0;
  bool cortada_ = false;  // linha maior que o buffer: só serve para cabeçalho que não usamos
  size_t lidos_ = 0;
  size_t esperado_ = 0;
  bool temTamanho_ = false;

  bool falhar(int status) { erro = status; estado_ = Estado::PRONTA; return true; }

  static bool copiar(char* dest, size_t cap, const char* de, size_t n) {
    if (n >= cap) return false;
    std::memcpy(dest, de, n);
    dest[n] = 0;
    return true;
  }

  bool fimDeLinha() {
    if (estado_ == Estado::LINHA) {
      if (n_ == 0) return false;  // linha vazia antes do pedido é tolerada
      const char* a = std::strchr(linha_, ' ');
      if (!a || !copiar(metodo, sizeof metodo, linha_, (size_t)(a - linha_))) return falhar(400);
      const char* cam = a + 1;
      size_t tam = std::strcspn(cam, " ?");  // a query é ignorada: nada vale pela URL
      if (!copiar(caminho, sizeof caminho, cam, tam)) return falhar(404);
      estado_ = Estado::CABECALHO;
      return false;
    }
    if (n_ == 0) return fimDosCabecalhos();
    char* dp = std::strchr(linha_, ':');
    if (!dp) return falhar(400);
    *dp = 0;
    for (char* p = linha_; *p; p++) if (*p >= 'A' && *p <= 'Z') *p = (char)(*p + 32);
    const char* v = dp + 1;
    while (*v == ' ' || *v == '\t') v++;
    size_t tam = std::strlen(v);
    while (tam && (v[tam - 1] == ' ' || v[tam - 1] == '\t')) tam--;
    bool ok = true;
    if (!std::strcmp(linha_, "x-glados-ts")) ok = copiar(ts, sizeof ts, v, tam);
    else if (!std::strcmp(linha_, "x-glados-nonce")) ok = copiar(nonce, sizeof nonce, v, tam);
    else if (!std::strcmp(linha_, "x-glados-hmac")) ok = copiar(hmac, sizeof hmac, v, tam);
    else if (!std::strcmp(linha_, "content-length")) {
      if (temTamanho_ || tam == 0 || cortada_) return falhar(400);
      esperado_ = 0;
      for (size_t i = 0; i < tam; i++) {
        if (v[i] < '0' || v[i] > '9') return falhar(400);
        esperado_ = esperado_ * 10 + (size_t)(v[i] - '0');
        if (esperado_ > CORPO_MAX) esperado_ = CORPO_MAX + 1;  // satura, não estoura
      }
      temTamanho_ = true;
    }
    return ok ? false : falhar(400);
  }

  bool fimDosCabecalhos() {
    if (std::strcmp(caminho, "/notify")) return falhar(404);
    if (std::strcmp(metodo, "POST")) return falhar(405);
    if (!temTamanho_) return falhar(411);
    if (esperado_ > CORPO_MAX) return falhar(413);
    if (esperado_ == 0) return falhar(400);
    estado_ = Estado::CORPO;
    return false;
  }
};

// ---------- nonce ----------
/**
 * Guarda de replay sem despejo dentro da janela. A GuardaNonce da ponte esquece
 * o 17º; aqui um nonce só sai quando o ts dele já venceu, e `piso` recusa
 * qualquer ts igual ou anterior ao que já foi esquecido, mesmo que o NTP
 * atrase o relógio. Tabela cheia recusa em vez de esquecer.
 */
class Guarda {
 public:
  static constexpr int VAGAS = 48;
  enum class R : uint8_t { OK, REPETIDO, VENCIDO, CHEIA, INVALIDO };

  /**
   * Chame quando o relógio acertar neste boot. A memória dos nonces se perde
   * no reinício; o que valia antes tem ts <= agora + 30, então só aceita acima disso.
   */
  void iniciar(long long agora) {
    if (iniciada_) return;
    iniciada_ = true;
    piso_ = agora + ponteproto::JANELA_S;
  }
  bool iniciada() const { return iniciada_; }
  long long piso() const { return piso_; }

  R registrar(const char* nonce, long long ts, long long agora) {
    size_t n = std::strlen(nonce);
    if (n < 16 || n > 64) return R::INVALIDO;
    if (!iniciada_ || ts <= piso_) return R::VENCIDO;
    for (auto& v : vagas_)
      if (v.nonce[0] && v.ts + ponteproto::JANELA_S < agora) {
        if (v.ts > piso_) piso_ = v.ts;
        v.nonce[0] = 0;
      }
    if (ts <= piso_) return R::VENCIDO;
    Vaga* livre = nullptr;
    for (auto& v : vagas_) {
      if (!v.nonce[0]) { if (!livre) livre = &v; }
      else if (!std::strcmp(v.nonce, nonce)) return R::REPETIDO;
    }
    if (!livre) return R::CHEIA;
    std::memcpy(livre->nonce, nonce, n + 1);
    livre->ts = ts;
    return R::OK;
  }

 private:
  struct Vaga { char nonce[65] = ""; long long ts = 0; };
  Vaga vagas_[VAGAS];
  long long piso_ = 0;
  bool iniciada_ = false;
};

// ---------- verificador ----------
/** HMAC-SHA256: mbedtls no robô, OpenSSL no teste. */
typedef void (*HmacFn)(const uint8_t* chave, const std::string& texto, uint8_t out[32]);

struct Veredito { int status; const char* motivo; };

inline bool lerTs(const char* s, long long& ts) {
  size_t n = std::strlen(s);
  if (n == 0 || n > 12) return false;
  ts = 0;
  for (; *s; s++) {
    if (*s < '0' || *s > '9') return false;
    ts = ts * 10 + (*s - '0');
  }
  return true;
}

/** `chave` nula = robô sem chave; `agora` = 0 enquanto o relógio não sincronizou. */
inline Veredito verificar(const Requisicao& r, const uint8_t* chave, long long agora, Guarda& guarda, HmacFn hmac) {
  if (r.erro == 405) return {405, "use POST"};
  if (r.erro) return {r.erro, "pedido recusado"};
  if (!r.pronta()) return {400, "pedido incompleto"};
  if (!chave) return {503, "robo sem chave: use 'ponte chave'"};
  if (agora <= 0) return {503, "relogio do robo ainda nao sincronizou"};
  guarda.iniciar(agora);

  long long ts;
  uint8_t veio[32], certo[32];
  if (!lerTs(r.ts, ts) || !ponteproto::deHex(r.hmac, veio, 32)) return {401, "assinatura ausente ou malformada"};
  hmac(chave, ponteproto::textoAssinado(ponteproto::VERSAO, "notify", ts, r.nonce, std::string(r.corpo, r.tamCorpo)), certo);
  if (!ponteproto::iguaisConstante(veio, certo, 32)) return {401, "assinatura invalida"};
  if (!ponteproto::relogioOk(ts, agora)) return {401, "relogio fora da janela de 30 s"};
  switch (guarda.registrar(r.nonce, ts, agora)) {
    case Guarda::R::OK: return {200, "ok"};
    case Guarda::R::REPETIDO: return {409, "nonce repetido"};
    case Guarda::R::CHEIA: return {429, "muitos avisos em 30 s"};
    case Guarda::R::VENCIDO: return {503, "robo recem-ligado ou aviso velho: assine de novo em 30 s"};
    default: return {400, "nonce invalido"};
  }
}

}  // namespace notify
