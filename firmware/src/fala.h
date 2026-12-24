#pragma once
// fala.h — o que fala.cpp oferece além do falar() do app.h. Só chame do loop().
#include <Arduino.h>
#include "fala_fila.h"

/** falar() com prioridade: ALTA para plano esperando o botão, BAIXA para comentário solto. */
void falarCom(const String& texto, fala::Prioridade p);
void falaTick(unsigned long agora);  // chamado por vozTick()
bool falaAtiva();                    // texto ou áudio saindo agora
