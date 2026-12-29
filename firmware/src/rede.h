#pragma once
#include <Arduino.h>
// rede.h — Wi-Fi, relógio (NTP) e watchdog. Dona: frente A.
// Nada aqui bloqueia: a máquina de estados está em rede_estado.h, e o HTTP
// roda em tarefa própria (http_tarefa.h).
void redeBegin();                    // setup(): começa a conectar, se houver SSID
void redeTick(unsigned long agora);  // loop(): reconexão, respostas HTTP e clima

/** Rede em uso: a gravada pelo app ou pelo portal (NVS); sem ela, a do secrets.h. */
const String& redeSsid();
enum class RedeSit { SEM, CONECTANDO, CONECTADA };
RedeSit redeSituacao();
/** Testa a rede nova. Só grava se conectar; se falhar, volta para a anterior. */
void redeTrocar(const String& ssid, const String& senha);
bool redeTestando();
const char* redeErro();          // "" | "senha" | "nao_achada" | "falhou", da última troca
bool redeSemSaida();             // 3 tentativas seguidas sem nunca ter conectado
void redeVarrer();               // procura redes sem travar
int redeVarredura();             // -1 procurando, ou quantas achou

bool redeConectada();        // tem IP agora? (pode chamar de qualquer tarefa)
long long redeRelogioUtc();  // epoch em segundos, ou 0 se o NTP ainda não acertou

/** Alimenta o watchdog da tarefa atual (10 s). Para esperas longas de propósito. */
void redeAlimentar();
