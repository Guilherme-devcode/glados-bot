#pragma once
// weather.h — clima atual pela Open-Meteo (gratuita, sem chave).
// A busca roda na tarefa HTTP; nada aqui bloqueia.
#include <Arduino.h>

struct Clima {
  bool ok = false;
  float temp = 0;
  int codigo = 0;
};

struct HttpResposta;

/** Último valor (até 1 h). Se não há ou está velho, agenda a busca e devolve o que tem. */
Clima weatherFetch();
/** true enquanto um weatherFetch() que voltou vazio ainda espera a resposta. */
bool weatherBuscando();
/** true uma vez, quando chega a resposta desse weatherFetch() vazio (ok = false se falhou). */
bool weatherTake(Clima& c);

// Chamados pelo rede.cpp.
void weatherTick(unsigned long agora);  // mantém o valor fresco
void weatherResposta(const HttpResposta& r);
