#pragma once
// voz_cliente.h — sessões de voz com a ponte (contrato 5.1). Dona: frente B.
//
// Este módulo não conhece o WebSocket: quem liga os dois é o ponte.cpp, com vozLigar()
// (saída) e vozAoReceber*() (entrada). Tudo roda no loop(), nunca em outra tarefa.
#include <cstddef>
#include <cstdint>
#include <Arduino.h>
#include "voz_sessao.h"

void vozBegin();
void vozTick(unsigned long agora);  // também chama falaTick()

// ---------- ligação com a ponte ----------
void vozLigar(const VozTransporte& t);
/** voz.* e fala.*, depois de conferido o envelope. Devolve false se o tipo não é de voz. */
bool vozAoReceberJson(const char* tipo, const char* corpo);
void vozAoReceberBinario(const uint8_t* buf, size_t n);
void vozAoDesconectar();
/**
 * false = o buffer do alto-falante está cheio: não chame ws.loop() agora. O TCP segura a
 * ponte e nenhum pedaço da fala se perde. Libera em até ~40 ms.
 */
bool vozPodeReceber();

// ---------- gatilho e estado ----------
/**
 * Duplo toque no BOOT: abre o microfone; de novo enquanto ouve = "terminei". Cala a fala
 * em curso. Devolve false só se não há microfone (aí o toque pode valer outra coisa).
 */
bool vozOuvir();
enum class VozEstado { PARADA, OUVINDO, ENVIANDO, PENSANDO };
VozEstado vozEstado();  // para o rosto: ouvindo, mandando a fala, esperando a ponte

/** Microfone sempre aberto, para atender pelo nome. Quem procura o nome é a ponte, no PC. */
bool vozEscutaContinua();
void vozMudarEscuta(bool ligada);
/** A escuta de agora é a da sala, e não a do botão. */
bool vozDeFundo();

bool vozFalando();     // áudio da ponte chegando ou tocando
void vozPararFala();   // cala e ignora o resto dessa fala

/** Trata "voz" (estado) e "voz bipe" (testa o alto-falante) no Serial. */
bool vozComandoSerial(const String& linha, String& resposta);
