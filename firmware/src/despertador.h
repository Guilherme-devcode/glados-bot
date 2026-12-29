#pragma once
// despertador.h — o galo na tela e, sem o app, também o canto. A lógica está em despertador_logic.h.
#include <Arduino.h>

void despertadorBegin();
void despertadorTick(unsigned long agora);
/** Horários que o app marcou (segundos desde 1970), em ordem. Ficam gravados. */
void despertadorGuardar(const uint32_t* h, int n);
/** O app está tocando: um toque no botão ou um gesto precisa avisá-lo. */
void despertadorNoApp(bool tocando);
void despertadorGalo(const char* hora);  // mostra o galo com a hora ao lado
/** true se estava tocando, e parou. Quem chama não faz mais nada com o toque. */
bool despertadorCalar();
bool despertadorCantando();  // sozinho, sem o app
