#pragma once
// weather.h — clima atual pela Open-Meteo (gratuita, sem chave).
#include <Arduino.h>

struct Clima {
  bool ok = false;
  float temp = 0;
  int codigo = 0;
};

Clima weatherFetch();  // bloqueia ~1 s; false em ok se faltar Wi-Fi ou a resposta vier estranha
