#pragma once
// app.h — estado e funções compartilhados entre os pedaços do main.cpp.
// Os objetos são definidos em main.cpp; cada módulo cuida de um assunto:
//   comandos.cpp  Serial, comandos de controle, NLU e responder()
//   botao.cpp     BOOT (tapinha, modo, confirmação da ponte) e gesto
//   ponte_ui.cpp  eventos da ponte viram rosto e fala
//   fala.cpp      falar() sem travar o loop (fila; ver fala.h)
//   rotinas.cpp   ícones, pomodoro, reunião, madrugada, falas espontâneas
#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include "config.h"
#include "eye.h"
#include "emotions.h"
#include "gimbal.h"
#include "personality.h"
#include "offline_assistant.h"
#include "memory.h"
#include "notifier.h"
#include "features_logic.h"
#include "ponte.h"

enum Modo { MODO_PET, MODO_GLADOS, MODO_WHEATLEY };

// ---------- estado (main.cpp) ----------
extern Modo modo;
extern Adafruit_SSD1306 display;
extern GladosEye eye;
extern EmotionEngine emotions;
extern Gimbal gimbal;
extern OfflineAssistant offline;
extern GladosMemory memory;
extern Notifier notifier;
extern Ponte ponte;  // tarefas no PC pelo Claude Code (ver ponte.h)

// ---------- fala.cpp ----------
void falar(const String& texto);
void falarAleatoria();
void gimbalTick(unsigned long agora);  // move os servos a 50 Hz

// ---------- rotinas.cpp ----------
extern feat::Pomodoro pomo;
extern feat::Reuniao reuniao;
bool mostrarIcone(const char* nome, const String& texto = "");
bool silencio();
void falarSe(const String& t);  // só fala fora de reunião
void reagirElogio();            // carinhosa; apaixonada se a afinidade passa de 50
extern int brilhoPct;           // brilho escolhido, em %; rotinas.cpp manda para a tela
void pomodoroEvento(feat::Pomodoro::Evento ev);
void iniciarReuniao(unsigned minutos);
void rotinasBegin();
void rotinasTick(unsigned long agora);

// ---------- comandos.cpp ----------
void comandosTick();
void responder(const String& entrada);
bool processarControle(const String& cmdBaixa);
void trocarModo();              // o próximo da volta
void definirModo(Modo novo);
const char* nomeModo();         // "glados", "pet" ou "wheatley"
void mostrarAjuda();
int brilho();
void mudarBrilho(int pct);

// ---------- botao.cpp ----------
void botaoBegin();
void botaoTick(unsigned long agora);

// ---------- ponte_ui.cpp ----------
void ponteUiTick(unsigned long agora);
bool ponteTrabalhando();  // tarefa em andamento no PC, sem esperar o botão
