#pragma once
// jogos.h — jogos na tela do robô (regras em jogos_logic.h, desenho em jogos_tela.h).
// UP e DOWN juntos (toque curto) abrem a lista; UP/DOWN escolhem; BOOT joga; segurar BOOT volta.
// Com o PC ligado, também abre e joga por voz e pelo app. Nada aqui precisa de rede.
#include <Arduino.h>

void jogosBegin();
void jogosTick(unsigned long agora);
bool jogosAtivo();
const char* jogosNome();                        // "" fora de jogo
/** O jogo está na tela agora? Plano da ponte e despertador passam na frente. */
bool jogosNaTela();
bool jogosPong();  // a bola pede mais quadros no espelho do app
/** Entrega os botões ao jogo. true = foram dele; também logo depois de sair, até soltar tudo. */
bool jogosBotoes(bool boot, bool cima, bool baixo, unsigned long agora);
/** O app acabou de perguntar: manda a partida inteira de novo. */
void jogosContar();
void jogosAbrirLista();
/** "abrir", "velha", "sair", "diz 5"... false se não conhece. */
bool jogosComando(const String& c);
