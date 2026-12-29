#pragma once
// painel.h — conversa com o app GLaDOS no PC (glados-assistant, ponte/src/app).
//
// Mesmo JSON por dois caminhos:
//   USB:   "painel {...}" no Serial; a resposta sai em uma linha "@painel {...}".
//   PONTE: mensagem assinada do tipo "painel", nos dois sentidos.
//   A tela (op "tela") vai em binário assinado pela ponte, ou em "@tela" pelo USB, e só enquanto o app pede.
// Trocar o Wi-Fi só vale por USB (ou pelo portal): na ponte a senha iria sem cifra.
// Nada aqui aprova tarefa: isso continua sendo só o botão BOOT.
#include <Arduino.h>

enum class PainelVia { USB, PONTE };

void painelBegin();                                   // volume e brilho gravados
void painelReceber(const char* json, PainelVia via);  // só enfileira
void painelTick(unsigned long agora);
void painelFala(const String& texto);   // ela disse algo
void painelDespertei();                 // tocaram nela com o despertador do app tocando
void painelSusto();                     // barulho súbito
bool painelOuvido();  // há app escutando?
void painelMesa(const String& json);  // a partida como está, para o tabuleiro do app
void painelJogo(const char* jogo, const char* ev);  // o que houve na partida: o app comenta em voz alta
void painelGesto(const char* nome);     // o sensor viu algo
