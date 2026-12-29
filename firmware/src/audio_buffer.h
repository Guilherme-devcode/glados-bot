#pragma once
// audio_buffer.h — buffer circular e contas de nível do áudio. Lógica pura, sem
// Arduino (teste: tests/host/voz_test.cpp).
//
// BufferCircular: UM produtor e UM consumidor, cada um na sua tarefa, sem trava.
// Tamanho fixo, potência de 2. Cheio: escrever() guarda só o que cabe e devolve
// quantas amostras entraram (as novas se perdem, nunca as já guardadas).
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace audiobuf {

template <size_t N>
class BufferCircular {
  static_assert(N >= 2 && (N & (N - 1)) == 0, "o tamanho precisa ser potencia de 2");

 public:
  // --- lado do produtor ---
  size_t escrever(const int16_t* a, size_t n) {
    uint32_t e = esc_.load(std::memory_order_relaxed);
    size_t livre = N - (size_t)(e - lei_.load(std::memory_order_acquire));
    if (n > livre) n = livre;
    for (size_t i = 0; i < n; i++) dados_[(e + i) & (N - 1)] = a[i];
    esc_.store(e + (uint32_t)n, std::memory_order_release);
    return n;
  }
  /** Joga fora tudo o que foi escrito até agora; o consumidor obedece no próximo ler(). */
  void descartar() {
    marca_.store(esc_.load(std::memory_order_relaxed), std::memory_order_relaxed);
    temMarca_.store(true, std::memory_order_release);
  }

  // --- lado do consumidor ---
  size_t ler(int16_t* s, size_t n) {
    aplicarMarca();
    uint32_t l = lei_.load(std::memory_order_relaxed);
    size_t ha = (size_t)(esc_.load(std::memory_order_acquire) - l);
    if (n > ha) n = ha;
    for (size_t i = 0; i < n; i++) s[i] = dados_[(l + i) & (N - 1)];
    lei_.store(l + (uint32_t)n, std::memory_order_release);
    return n;
  }
  /** Esvazia pelo lado de quem lê. */
  void limpar() {
    aplicarMarca();
    lei_.store(esc_.load(std::memory_order_acquire), std::memory_order_release);
  }

  // --- qualquer lado ---
  size_t usado() const {
    uint32_t l = lei_.load(std::memory_order_acquire);  // antes de esc_: nunca fica negativo
    return (size_t)(esc_.load(std::memory_order_acquire) - l);
  }
  size_t espaco() const { size_t u = usado(); return u >= N ? 0 : N - u; }
  static constexpr size_t capacidade() { return N; }

 private:
  int16_t dados_[N] = {0};
  std::atomic<uint32_t> esc_{0}, lei_{0}, marca_{0};
  std::atomic<bool> temMarca_{false};

  void aplicarMarca() {
    if (!temMarca_.exchange(false, std::memory_order_acquire)) return;
    uint32_t m = marca_.load(std::memory_order_relaxed);
    if ((int32_t)(m - lei_.load(std::memory_order_relaxed)) > 0) lei_.store(m, std::memory_order_release);
  }
};

/** RMS sem a componente contínua (microfones MEMS têm deslocamento). */
inline float rms(const int16_t* a, size_t n) {
  if (!n) return 0;
  int64_t soma = 0, quad = 0;
  for (size_t i = 0; i < n; i++) { soma += a[i]; quad += (int32_t)a[i] * a[i]; }
  float media = (float)soma / (float)n;
  float v = (float)quad / (float)n - media * media;
  return v > 0 ? sqrtf(v) : 0;
}

/**
 * Passa-altas de 2ª ordem (120 Hz em 16 kHz) para o microfone. Medido na placa: desvio
 * constante de ~1600 e ronco abaixo de 60 Hz mais forte que a voz, que enganavam o VAD.
 */
class PassaAltas {
 public:
  float passo(float x) {
    float y = kB * x + z1_;
    z1_ = -2 * kB * x - kA1 * y + z2_;
    z2_ = kB * x - kA2 * y;
    return y;
  }
  /** Já começa no desvio atual, sem o tranco de ligar. */
  void comecar(float x) { z1_ = -kB * x; z2_ = kB * x; }

 private:
  static constexpr float kB = 0.967227f, kA1 = -1.933380f, kA2 = 0.935529f;
  float z1_ = 0, z2_ = 0;
};

/** RMS -> 0..1 em escala de volume percebido: -55 dBFS = 0, -10 dBFS = 1. */
inline float nivelDeRms(float r) {
  if (r < 1) return 0;
  float x = (20.0f * log10f(r / 32768.0f) + 55.0f) / 45.0f;
  return x < 0 ? 0 : (x > 1 ? 1 : x);
}

/** Amostra de 32 bits do I2S -> 16 bits, com ganho (deslocamento menor = mais alto) e sem estourar. */
inline int16_t de32(int32_t v, int desloc) {
  v >>= desloc;
  return v > 32767 ? 32767 : (v < -32768 ? -32768 : (int16_t)v);
}

}  // namespace audiobuf
