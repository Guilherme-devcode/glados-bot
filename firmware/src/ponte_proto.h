#pragma once
// ponte_proto.h — partes puras do protocolo da ponte com o PC (glados-assistant/ponte).
// Sem Arduino aqui: só std::string, para rodar também nos testes do PC
// (tests/host/ponte_test.cpp), com o mesmo vetor de HMAC que a ponte em Node testa.
//
// Envelope: { "v": 1, "tipo", "ts", "nonce", "dados", "hmac" }
//   dados = corpo já serializado em JSON (texto)
//   texto assinado = v \n tipo \n ts \n nonce \n dados
//   hmac = HMAC-SHA256(chave de 32 bytes, texto assinado), hex minúsculo

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

namespace ponteproto {

constexpr int VERSAO = 1;
constexpr long long JANELA_S = 30;
constexpr size_t CHAVE_BYTES = 32;
constexpr size_t TEXTO_MAX = 400;  // bytes do pedido em UTF-8

/** Corta em até `max` bytes sem partir um caractere: UTF-8 inválido derruba o WebSocket. */
inline std::string cortarUtf8(std::string s, size_t max) {
  if (s.size() <= max) return s;
  while (max > 0 && ((unsigned char)s[max] & 0xC0) == 0x80) max--;
  s.resize(max);
  return s;
}

inline std::string textoAssinado(int v, const std::string& tipo, long long ts,
                                 const std::string& nonce, const std::string& dados) {
  std::string s;
  s.reserve(tipo.size() + nonce.size() + dados.size() + 32);
  s += std::to_string(v);
  s += '\n';
  s += tipo;
  s += '\n';
  s += std::to_string(ts);
  s += '\n';
  s += nonce;
  s += '\n';
  s += dados;
  return s;
}

inline std::string paraHex(const uint8_t* b, size_t n) {
  static const char* d = "0123456789abcdef";
  std::string s(n * 2, '0');
  for (size_t i = 0; i < n; i++) {
    s[2 * i] = d[b[i] >> 4];
    s[2 * i + 1] = d[b[i] & 15];
  }
  return s;
}

inline int valorHex(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

/** Converte exatamente n bytes; falha se o texto não tiver 2n dígitos hex. */
inline bool deHex(const std::string& h, uint8_t* out, size_t n) {
  if (h.size() != 2 * n) return false;
  for (size_t i = 0; i < n; i++) {
    int a = valorHex(h[2 * i]), b = valorHex(h[2 * i + 1]);
    if (a < 0 || b < 0) return false;
    out[i] = (uint8_t)((a << 4) | b);
  }
  return true;
}

/** Comparação em tempo constante (não para no primeiro byte diferente). */
inline bool iguaisConstante(const uint8_t* a, const uint8_t* b, size_t n) {
  uint8_t dif = 0;
  for (size_t i = 0; i < n; i++) dif |= (uint8_t)(a[i] ^ b[i]);
  return dif == 0;
}

/** agora <= 0 significa relógio desconhecido: aí só o HMAC e o nonce valem. */
inline bool relogioOk(long long ts, long long agora) {
  if (agora <= 0) return true;
  long long d = ts - agora;
  if (d < 0) d = -d;
  return d <= JANELA_S;
}

/** Lembra os últimos 16 nonces recebidos da ponte. */
struct GuardaNonce {
  std::string vistos[16];
  int prox = 0;
  bool registrar(const std::string& n) {
    if (n.size() < 16 || n.size() > 64) return false;
    for (const auto& v : vistos)
      if (v == n) return false;
    vistos[prox] = n;
    prox = (prox + 1) % 16;
    return true;
  }
};

// ---------- comandos do Serial: "ponte ..." ----------

struct AcaoInfo {
  std::string nome;
  std::vector<std::string> repos;
  bool texto = false;
  bool confirmar = false;
};

enum class Cmd { ESTADO, AJUDA, CHAVE, HOST, HOST_AUTO, ACOES, RECUSAR, CANCELAR, SIM_PROIBIDO, TAREFA, ERRO };

struct Comando {
  Cmd tipo = Cmd::ERRO;
  std::string acao, repo, texto;  // TAREFA
  std::string arg1, arg2;         // CHAVE (hex) / HOST (host, porta)
  std::string erro;               // ERRO
};

inline std::string minusculas(std::string s) {
  for (auto& c : s)
    if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
  return s;
}

inline std::vector<std::string> separar(const std::string& s) {
  std::vector<std::string> t;
  std::string cur;
  for (char c : s) {
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
      if (!cur.empty()) { t.push_back(cur); cur.clear(); }
    } else {
      cur += c;
    }
  }
  if (!cur.empty()) t.push_back(cur);
  return t;
}

/**
 * Interpreta uma linha do Serial que começa com "ponte".
 * Exemplos:
 *   ponte                       -> ESTADO
 *   ponte chave <64 hex>        -> CHAVE
 *   ponte host 192.168.0.10 8787 / ponte host auto
 *   ponte acoes | ponte ajuda | ponte nao | ponte cancelar
 *   ponte testes painel-jobs    -> TAREFA
 *   ponte pergunta glados-bot o que faz o eye.cpp?
 * "ponte sim" é recusado de propósito: só o botão aprova.
 */
inline Comando interpretar(const std::string& linha, const std::vector<AcaoInfo>& acoes) {
  Comando c;
  std::vector<std::string> t = separar(linha);
  if (t.empty() || minusculas(t[0]) != "ponte") { c.erro = "linha nao comeca com ponte"; return c; }
  if (t.size() == 1 || minusculas(t[1]) == "estado") { c.tipo = Cmd::ESTADO; return c; }
  const std::string p = minusculas(t[1]);

  // Nomes de ação vêm primeiro: uma ação pode se chamar "status".
  const AcaoInfo* a = nullptr;
  for (const auto& x : acoes)
    if (x.nome == p) a = &x;

  if (!a) {
    if (p == "ajuda") { c.tipo = Cmd::AJUDA; return c; }
    if (p == "acoes" || p == "ações") { c.tipo = Cmd::ACOES; return c; }
    if (p == "nao" || p == "não" || p == "recusar") { c.tipo = Cmd::RECUSAR; return c; }
    if (p == "cancelar") { c.tipo = Cmd::CANCELAR; return c; }
    if (p == "sim" || p == "aprovar" || p == "confirmar") { c.tipo = Cmd::SIM_PROIBIDO; return c; }
    if (p == "chave") {
      uint8_t tmp[CHAVE_BYTES];
      if (t.size() != 3 || !deHex(minusculas(t[2]), tmp, CHAVE_BYTES)) { c.erro = "use: ponte chave <64 digitos hex>"; return c; }
      c.tipo = Cmd::CHAVE;
      c.arg1 = minusculas(t[2]);
      return c;
    }
    if (p == "host") {
      if (t.size() == 3 && minusculas(t[2]) == "auto") { c.tipo = Cmd::HOST_AUTO; return c; }
      if (t.size() < 3 || t.size() > 4) { c.erro = "use: ponte host <ip> [porta] ou ponte host auto"; return c; }
      c.tipo = Cmd::HOST;
      c.arg1 = t[2];
      c.arg2 = t.size() == 4 ? t[3] : "";
      return c;
    }
    c.erro = acoes.empty() ? "ponte sem lista de acoes (desconectada?)" : "acao desconhecida: " + p;
    return c;
  }

  size_t i = 2;
  c.acao = a->nome;
  if (!a->repos.empty()) {
    if (i < t.size()) {
      const std::string r = minusculas(t[i]);
      for (const auto& x : a->repos)
        if (x == r) { c.repo = r; i++; break; }
    }
    if (c.repo.empty()) {
      if (a->repos.size() == 1) c.repo = a->repos[0];
      else { c.erro = "diga o repositorio: " + a->nome + " <repo>"; return c; }
    }
  }
  std::string resto;
  for (; i < t.size(); i++) {
    if (!resto.empty()) resto += ' ';
    resto += t[i];
  }
  if (!resto.empty() && !a->texto) { c.erro = "a acao " + a->nome + " nao aceita texto"; return c; }
  if (resto.empty() && a->texto) { c.erro = "diga o que quer depois de " + a->nome; return c; }
  c.texto = cortarUtf8(resto, TEXTO_MAX);
  c.tipo = Cmd::TAREFA;
  return c;
}

}  // namespace ponteproto
