#pragma once
// audio.h — microfone e alto-falante I2S, 16 kHz mono 16 bits. Dona: frente B.
// Cada um tem sua tarefa e seu buffer circular fixo; estas funções são para o loop()
// e nunca esperam. Sem pinos no config.h, tudo aqui vira "nada" e devolve 0/false.
#include <cstddef>
#include <cstdint>

void audioBegin();
void audioTick(unsigned long agora);
// Nível do som agora, 0..1 (microfone enquanto ouve, alto-falante enquanto
// fala). O olho usa para a pupila. 0 sem áudio.
float audioNivel();

bool audioMicOk();  // configurado e com o driver no ar
bool audioSpkOk();

// ---------- microfone ----------
void audioMicAbrir(bool aberto);            // fechado, nenhuma amostra é lida
size_t audioMicLer(int16_t* pcm, size_t n);
size_t audioMicDisponivel();
void audioMicLimpar();
uint32_t audioMicPerdidas();                // amostras que não couberam no buffer

// ---------- alto-falante ----------
size_t audioEspaco();                       // amostras que ainda cabem
bool audioTocar(const int16_t* pcm, size_t n);  // tudo ou nada: sem espaço, descarta o bloco
void audioFimDaFala();                      // não vem mais nada: toca até o fim o que sobrou
void audioParar();                          // cala agora
bool audioTocando();
uint32_t audioSpkPerdidas();
int audioVolume();                          // 0 a 100
void audioFixarVolume(int v);
void audioMudarVolume(int passo);           // vale até desligar
