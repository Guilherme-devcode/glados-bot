#pragma once
// rede_estado.h — máquina de estados do Wi-Fi, sem Arduino (testada no PC em
// tests/host/rede_test.cpp). Só decide; quem mexe no rádio é o rede.cpp.
//
//   CONECTANDO --(ligou)--> CONECTADA --(caiu)--> ESPERANDO --(venceu)--> CONECTANDO
//   CONECTANDO --(15 s)---> ESPERANDO, com espera de 1, 2, 4... até 60 s.
#include <cstdint>

namespace rede {

constexpr uint32_t TENTATIVA_MS = 15000;
constexpr uint32_t ESPERA_MIN_MS = 1000;
constexpr uint32_t ESPERA_MAX_MS = 60000;

enum class Estado : uint8_t { DESLIGADA, CONECTANDO, CONECTADA, ESPERANDO };
enum class Acao : uint8_t {
  NADA,
  CONECTAR,  // chame WiFi.begin()
  DESISTIR,  // a tentativa venceu: chame WiFi.disconnect()
  SUBIU,     // a rede acabou de subir (acerte o relógio)
  CAIU       // a rede acabou de cair
};

class Maquina {
 public:
  Estado estado() const { return estado_; }
  uint32_t esperaMs() const { return espera_; }  // espera atual, em ESPERANDO

  /** Sem SSID fica DESLIGADA para sempre. */
  Acao begin(uint32_t agora, bool temSsid) {
    if (!temSsid) { estado_ = Estado::DESLIGADA; return Acao::NADA; }
    return conectar(agora);
  }

  /** `ligado` = o rádio tem IP. A subtração sem sinal aguenta a volta do millis(). */
  Acao tick(uint32_t agora, bool ligado) {
    if (estado_ == Estado::DESLIGADA) return Acao::NADA;
    if (estado_ == Estado::CONECTADA) {
      if (ligado) return Acao::NADA;
      esperar(agora);
      return Acao::CAIU;
    }
    if (ligado) {  // vale também se o IP chegar atrasado, durante a espera
      estado_ = Estado::CONECTADA;
      proxima_ = ESPERA_MIN_MS;
      return Acao::SUBIU;
    }
    if (estado_ == Estado::CONECTANDO) {
      if (agora - desde_ < TENTATIVA_MS) return Acao::NADA;
      esperar(agora);
      return Acao::DESISTIR;
    }
    return agora - desde_ >= espera_ ? conectar(agora) : Acao::NADA;
  }

 private:
  Estado estado_ = Estado::DESLIGADA;
  uint32_t desde_ = 0;
  uint32_t espera_ = 0;
  uint32_t proxima_ = ESPERA_MIN_MS;

  Acao conectar(uint32_t agora) {
    estado_ = Estado::CONECTANDO;
    desde_ = agora;
    return Acao::CONECTAR;
  }
  void esperar(uint32_t agora) {
    estado_ = Estado::ESPERANDO;
    desde_ = agora;
    espera_ = proxima_;
    proxima_ = proxima_ * 2 > ESPERA_MAX_MS ? ESPERA_MAX_MS : proxima_ * 2;
  }
};

}  // namespace rede
