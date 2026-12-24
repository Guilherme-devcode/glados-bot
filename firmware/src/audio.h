#pragma once
// audio.h — microfone e alto-falante I2S. Dona: frente B.
void audioBegin();
void audioTick(unsigned long agora);
// Nível do som agora, 0..1 (microfone enquanto ouve, alto-falante enquanto
// fala). O olho usa para a pupila. 0 sem áudio.
float audioNivel();
