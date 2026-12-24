#pragma once
// vad.h — detector de voz por energia (VAD). Puro, testado no PC.
//
// Trabalha em quadros de 20 ms. O piso de ruído é o menor volume visto nos últimos
// 1 a 2 s: fala tem pausas curtas e o piso não sobe com ela; ventilador ou apito
// constante não tem pausa, vira piso e a "fala" termina sozinha.
// Histerese: precisa passar de um limiar alto por 60 ms para começar e ficar abaixo
// de um limiar menor por 700 ms para terminar.
#include <cstddef>
#include <cstdint>
#include "audio_buffer.h"

namespace vad {

constexpr int TAXA = 16000;
constexpr size_t AMOSTRAS = 320;  // 20 ms
constexpr int MS = 20;

struct Config {
  float fatorInicio = 3.0f;    // começa em piso x 3
  float fatorFim = 1.8f;       // termina abaixo de piso x 1,8
  float minimo = 120.0f;       // RMS mínimo para ser voz, por mais quieta que seja a sala
  int quadrosInicio = 3;       // 60 ms
  int quadrosFim = 35;         // 700 ms
  int quadrosMax = 750;        // 15 s
};

enum class Ev { NADA, INICIO, FIM, FIM_MAX };

class Vad {
 public:
  Config cfg;

  Ev quadro(const int16_t* pcm, size_t n = AMOSTRAS) {
    float r = audiobuf::rms(pcm, n);
    ultimo_ = r;
    if (r > pico_) pico_ = r;
    atualizarPiso(r);
    if (!falando_) {
      seguidos_ = r >= limiarInicio() ? seguidos_ + 1 : 0;
      if (seguidos_ < cfg.quadrosInicio) return Ev::NADA;
      falando_ = true;
      seguidos_ = 0;
      duracao_ = 0;
      return Ev::INICIO;
    }
    duracao_++;
    seguidos_ = r < limiarFim() ? seguidos_ + 1 : 0;
    if (seguidos_ >= cfg.quadrosFim) { parar(); return Ev::FIM; }
    if (duracao_ >= cfg.quadrosMax) { parar(); return Ev::FIM_MAX; }
    return Ev::NADA;
  }

  /** Volta a esperar fala. O piso aprendido fica: serve para a próxima escuta. */
  void parar() { falando_ = false; seguidos_ = 0; duracao_ = 0; }
  void zerarPico() { pico_ = 0; }

  bool falando() const { return falando_; }
  float piso() const { return piso_; }
  float ultimo() const { return ultimo_; }
  float pico() const { return pico_; }
  float limiarInicio() const { return maior(piso_ * cfg.fatorInicio, cfg.minimo); }
  float limiarFim() const { return maior(piso_ * cfg.fatorFim, cfg.minimo * 0.7f); }

 private:
  static constexpr int JANELA = 50;  // 1 s
  static constexpr float PISO_MIN = 10.0f, PISO_MAX = 4000.0f;
  bool falando_ = false;
  int seguidos_ = 0, duracao_ = 0, naJanela_ = 0;
  float piso_ = 40.0f, ultimo_ = 0, pico_ = 0;
  float minAtual_ = 1e9f, minAnterior_ = 1e9f;

  static float maior(float a, float b) { return a > b ? a : b; }

  void atualizarPiso(float r) {
    if (r < 1) return;  // zeros exatos: microfone ainda acordando, não é silêncio de sala
    if (r < minAtual_) minAtual_ = r;
    if (r < piso_) piso_ += 0.3f * (r - piso_);  // desce rápido
    if (++naJanela_ >= JANELA) {
      naJanela_ = 0;
      float m = minAtual_ < minAnterior_ ? minAtual_ : minAnterior_;
      if (minAnterior_ < 1e8f && m > piso_) piso_ = m;  // sobe só com 2 s de prova
      minAnterior_ = minAtual_;
      minAtual_ = 1e9f;
    }
    if (piso_ < PISO_MIN) piso_ = PISO_MIN;
    if (piso_ > PISO_MAX) piso_ = PISO_MAX;
  }
};

}  // namespace vad
