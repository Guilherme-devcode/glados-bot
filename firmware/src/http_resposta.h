#pragma once
// http_resposta.h — leitura das respostas HTTP (GitHub e Open-Meteo), sem
// Arduino; testada no PC em tests/host/http_test.cpp. O corpo é cortado em
// CORPO_MAX: os campos que interessam vêm no começo da resposta.
#include <cstddef>
#include <cstdlib>
#include <cstring>

namespace httpres {

/** Separa status, cabeçalhos e corpo (com ou sem chunked), byte a byte. */
class Leitor {
 public:
  static constexpr size_t CORPO_MAX = 6144;

  void limpar() {
    status_ = 0; n_ = tam_ = 0; falta_ = -1; chunked_ = false; fase_ = STATUS; corpo_[0] = 0;
  }
  int status() const { return status_; }
  const char* corpo() const { return corpo_; }
  /** Corpo inteiro, ou buffer cheio: não precisa ler mais. */
  bool completo() const { return fase_ == FIM; }

  void alimentar(char c) {
    switch (fase_) {
      case STATUS: case CABECALHO: case TAMANHO: case FIM_CHUNK:
        if (c == '\r') return;
        if (c != '\n') { if (n_ < sizeof linha_ - 1) linha_[n_++] = c; return; }
        linha_[n_] = 0;
        n_ = 0;
        fimDeLinha();
        return;
      case CORPO:
        corpo_[tam_++] = c;
        corpo_[tam_] = 0;
        if (tam_ == CORPO_MAX) { fase_ = FIM; return; }
        if (falta_ > 0 && --falta_ == 0) fase_ = chunked_ ? FIM_CHUNK : FIM;
        return;
      case FIM: return;
    }
  }

 private:
  enum Fase { STATUS, CABECALHO, TAMANHO, CORPO, FIM_CHUNK, FIM };
  Fase fase_ = STATUS;
  int status_ = 0;
  char linha_[96] = "";
  size_t n_ = 0;
  char corpo_[CORPO_MAX + 1] = "";
  size_t tam_ = 0;
  long falta_ = -1;  // bytes que faltam no corpo/chunk; -1 = até fechar a conexão
  bool chunked_ = false;

  void fimDeLinha() {
    if (fase_ == STATUS) {
      const char* s = std::strchr(linha_, ' ');
      status_ = !std::strncmp(linha_, "HTTP/", 5) && s ? std::atoi(s + 1) : 0;
      fase_ = status_ ? CABECALHO : FIM;
    } else if (fase_ == CABECALHO) {
      if (!linha_[0]) {
        fase_ = chunked_ ? TAMANHO : (falta_ == 0 ? FIM : CORPO);
        return;
      }
      for (char* p = linha_; *p; p++) if (*p >= 'A' && *p <= 'Z') *p = (char)(*p + 32);
      if (!std::strncmp(linha_, "content-length:", 15)) falta_ = std::atol(linha_ + 15);
      else if (!std::strncmp(linha_, "transfer-encoding:", 18) && std::strstr(linha_, "chunked")) chunked_ = true;
    } else if (fase_ == TAMANHO) {
      falta_ = std::strtol(linha_, nullptr, 16);
      fase_ = falta_ > 0 ? CORPO : FIM;
    } else {
      fase_ = TAMANHO;  // o CRLF depois de cada chunk
    }
  }
};

inline bool numeroApos(const char* corpo, const char* chave, float& out) {
  const char* p = std::strstr(corpo, chave);
  if (!p) return false;
  p += std::strlen(chave);
  char* fim;
  out = std::strtof(p, &fim);
  return fim != p;
}

/** "current":{"temperature_2m":31.4,"weather_code":2}, depois de "current_units". */
inline bool clima(const char* corpo, float& temp, int& codigo) {
  const char* cur = std::strstr(corpo, "\"current\":");
  float w;
  if (!cur || !numeroApos(cur, "\"temperature_2m\":", temp) || !numeroApos(cur, "\"weather_code\":", w)) return false;
  codigo = (int)w;
  return true;
}

/** Número do PR aberto mais novo; 0 se a lista veio vazia. */
inline bool prMaisNovo(const char* corpo, long& numero) {
  while (*corpo == ' ' || *corpo == '\n') corpo++;
  if (*corpo != '[') return false;
  const char* p = std::strstr(corpo, "\"number\":");
  if (!p) { numero = 0; return std::strchr(corpo, '{') == nullptr; }
  numero = std::atol(p + 9);
  return numero > 0;
}

/** Última execução do Actions. O id passa de 2^31: fica como texto. */
inline bool ultimaExecucao(const char* corpo, char* id, size_t cap, bool& sucesso) {
  const char* i = std::strstr(corpo, "\"id\":");
  const char* k = std::strstr(corpo, "\"conclusion\":\"");
  if (!i || !k) return false;
  i += 5;
  while (*i == ' ') i++;
  size_t n = std::strspn(i, "0123456789");
  if (n == 0 || n >= cap) return false;
  std::memcpy(id, i, n);
  id[n] = 0;
  sucesso = !std::strncmp(k + 14, "success\"", 8);
  return true;
}

}  // namespace httpres
