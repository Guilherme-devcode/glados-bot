#pragma once
// rede.h — Wi-Fi, relógio (NTP) e watchdog. Dona: frente A.
// Nada aqui bloqueia: a máquina de estados está em rede_estado.h, e o HTTP
// roda em tarefa própria (http_tarefa.h).
void redeBegin();                    // setup(): começa a conectar, se houver SSID
void redeTick(unsigned long agora);  // loop(): reconexão, respostas HTTP e clima

bool redeConectada();        // tem IP agora? (pode chamar de qualquer tarefa)
long long redeRelogioUtc();  // epoch em segundos, ou 0 se o NTP ainda não acertou

/** Alimenta o watchdog da tarefa atual (10 s). Para esperas longas de propósito. */
void redeAlimentar();
