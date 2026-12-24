#pragma once
// fala_fila.h — fila de falas sem travar o loop. Pura (o texto é String na placa e
// std::string no teste do PC).
//
// Quanto dura uma fala: o áudio da ponte, se houver; senão um tempo proporcional ao
// texto. Com outra fala esperando e sem áudio, a atual cede depois de 1,2 s.
// Prioridade ALTA (plano esperando o botão) passa na frente e corta uma fala comum
// em curso, até com áudio. Cheia: sai a mais velha da menor prioridade (ou a nova, se
// for ela a menos importante). Quem sai volta por `descartada`, para não sumir calada.
#include <cstddef>
#include <cstdint>

namespace fala {

enum class Prioridade : uint8_t { BAIXA, NORMAL, ALTA };
constexpr unsigned long MIN_MS = 1200, MAX_MS = 12000, POR_LETRA_MS = 60;

/** Tempo de fala simulado; conta letras, não bytes (UTF-8). */
template <class Texto>
unsigned long duracao(const Texto& t) {
  unsigned long letras = 0;
  for (size_t i = 0; i < (size_t)t.length(); i++)
    if (((uint8_t)t[i] & 0xC0) != 0x80) letras++;
  unsigned long d = letras * POR_LETRA_MS;
  return d < MIN_MS ? MIN_MS : (d > MAX_MS ? MAX_MS : d);
}

template <class Texto, int N>
class Fila {
 public:
  /** Devolve false se alguma fala saiu por falta de lugar (vai para `descartada`). */
  bool entrar(const Texto& t, Prioridade p, Texto& descartada) {
    bool coube = true;
    if (n_ == N) {
      int pior = 0;
      for (int i = 1; i < n_; i++) if (itens_[i].p < itens_[pior].p) pior = i;
      coube = false;
      if (p < itens_[pior].p) { descartada = t; return false; }
      descartada = itens_[pior].t;
      tirar(pior);
    }
    int pos = n_;
    while (pos > 0 && itens_[pos - 1].p < p) { itens_[pos] = itens_[pos - 1]; pos--; }
    itens_[pos].t = t;
    itens_[pos].p = p;
    n_++;
    return coube;
  }

  /** true quando uma fala começa agora: `texto` é ela e `cortar` manda parar o áudio da anterior. */
  bool tick(unsigned long agora, bool audio, Texto& texto, bool& cortar) {
    cortar = false;
    if (ativa_) {
      // O loop às vezes passa um `agora` um pouco mais velho que o do falar().
      unsigned long passou = (long)(agora - inicio_) < 0 ? 0 : agora - inicio_;
      if (audio) teveAudio_ = true;
      if (passou < MIN_MS) return false;
      bool urgente = n_ && itens_[0].p == Prioridade::ALTA && atual_ != Prioridade::ALTA;
      if (audio && !urgente) return false;
      if (!audio && !teveAudio_ && !n_ && passou < duracao_) return false;
      cortar = audio;
      ativa_ = false;
    }
    if (!n_) return false;
    texto = itens_[0].t;
    atual_ = itens_[0].p;
    tirar(0);
    duracao_ = duracao(texto);
    inicio_ = agora;
    teveAudio_ = false;
    ativa_ = true;
    return true;
  }

  bool ativa() const { return ativa_; }
  int esperando() const { return n_; }

 private:
  struct Item { Texto t; Prioridade p = Prioridade::NORMAL; };
  Item itens_[N];
  int n_ = 0;
  bool ativa_ = false, teveAudio_ = false;
  Prioridade atual_ = Prioridade::NORMAL;
  unsigned long inicio_ = 0, duracao_ = 0;

  void tirar(int i) {
    for (; i + 1 < n_; i++) itens_[i] = itens_[i + 1];
    n_--;
    itens_[n_].t = Texto();
  }
};

}  // namespace fala
