// gesto.cpp
#include "gesto.h"
#include "config.h"

#if GESTURE_ENABLED
#include <Wire.h>
#include <RevEng_PAJ7620.h>

static RevEng_PAJ7620 paj;

bool SensorGesto::begin() {
  // Abre o Wire1 nos pinos do sensor antes da biblioteca: no core 2.0.x o
  // begin() sem pinos dela vira no-op com o barramento já aberto.
  Wire1.begin(GESTURE_SDA_PIN, GESTURE_SCL_PIN, GESTURE_I2C_HZ);
  ativo_ = paj.begin(&Wire1) != 0;
  return ativo_;
}

gesto::Acao SensorGesto::tick(unsigned long agora) {
  if (!ativo_ || agora < proximaLeitura_) return gesto::Acao::NADA;
  proximaLeitura_ = agora + GESTURE_POLL_MS;
  gesto::Acao a = gesto::acaoDoGesto(static_cast<int>(paj.readGesture()));
  if (a == gesto::Acao::NADA) return a;
  if (!gesto::podeAceitar(agora, ultimoAceito_, jaAceitou_)) return gesto::Acao::NADA;
  ultimoAceito_ = agora;
  jaAceitou_ = true;
  return a;
}

#else

bool SensorGesto::begin() { return false; }
gesto::Acao SensorGesto::tick(unsigned long) { return gesto::Acao::NADA; }

#endif
