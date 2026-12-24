#pragma once
// gesto.h — sensor de gestos PAJ7620U2 do kit LAFVIN, no barramento I2C
// próprio (Wire1, pinos em config.h). Se o sensor não responder, o resto do
// robô segue normal: só não há gestos.
#include <Arduino.h>
#include "gesto_logic.h"

class SensorGesto {
 public:
  bool begin();                        // true se achou o PAJ7620
  gesto::Acao tick(unsigned long agora);  // NADA na maioria das vezes
  bool ativo() const { return ativo_; }

 private:
  bool ativo_ = false;
  unsigned long proximaLeitura_ = 0;
  unsigned long ultimoAceito_ = 0;
  bool jaAceitou_ = false;
};
