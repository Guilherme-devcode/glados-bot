#pragma once
// gesto.h — sensor de gestos PAJ7620U2 do kit LAFVIN, no barramento I2C
// próprio (Wire1, pinos em config.h). Se o sensor não responder, o resto do
// robô segue normal: só não há gestos.
#include <Arduino.h>
#include "gesto_logic.h"
#include "seguir_logic.h"

/** Para o app: sensor vivo e nome do último movimento visto ("" = nenhum). */
bool gestoAtivo();
const char* gestoUltimo();

/** O que está na frente do sensor: centro (0..3712, em relação à cabeça), pixels acesos (0..900) e brilho (0..255). Não diz o que é. */
struct Vulto { int x, y, tamanho, brilho; };
extern seguir::Seguidor seguidor;  // o que está perto; quem lê o sensor é o SensorGesto::tick
void gestoFingir(int graus, int y);  // teste sem ninguém na frente: vulto parado a tantos graus à direita, por 2,5 s
bool gestoVulto(Vulto& v);  // false se o sensor não respondeu ao ligar

class SensorGesto {
 public:
  bool begin();                        // true se achou o PAJ7620
  gesto::Acao tick(unsigned long agora);  // NADA na maioria das vezes
  bool ativo() const { return ativo_; }

 private:
  bool ativo_ = false;
  unsigned long proximaTentativa_ = 0;
  unsigned long proximaLeitura_ = 0;
  unsigned long ultimoAceito_ = 0;
  bool jaAceitou_ = false;
};
