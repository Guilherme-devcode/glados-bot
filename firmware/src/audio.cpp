// audio.cpp — gancho vazio; a captura e a reprodução I2S entram aqui (frente B).
#include "audio.h"

void audioBegin() {}
void audioTick(unsigned long agora) { (void)agora; }
float audioNivel() { return 0.0f; }
