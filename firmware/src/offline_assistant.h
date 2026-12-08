#pragma once
// offline_assistant.h — assistente local, estilo Alexa, sem internet.
// Intenções: hora, data, timer/alarme, lembrete, piada, cálculo,
// modo, "quem é você", "o que você sabe sobre mim".
// Clima é um stub honesto: precisa de internet, e ela diz isso,
// em vez de inventar uma previsão.
// Todas as respostas saem na voz da GLaDOS, em pt-BR.
// handle() devolve true quando reconheceu uma intenção.
#include <Arduino.h>
#include "nlu.h"

class OfflineAssistant {
 public:
  OfflineAssistant();
  bool handle(const String& input, String& reply);
  void tick(unsigned long now);  // dispara timers vencidos
  bool timerActive() const { return timerEnd_ > 0; }
  String timerStatus() const;
  void addReminder(const String& text);
  String reminders() const;
  // Ícone que a última intenção pede (ex.: lembrete -> agenda). true uma vez só.
  bool takeIcon(String& nome, String& texto);

  // Executa uma intenção entendida pelo nlu (hora, data, timers com rótulo,
  // lembretes agendados, cronômetro, contas, conversões, sorteios, piada...).
  // false = não é daqui: o main trata (pomodoro, jogos, memória, controle).
  bool executar(const nlu::Resultado& r, String& reply);
  static nlu::Contexto contexto();  // relógio atual (segDia = -1 sem sincronizar)

 private:
  unsigned long timerEnd_ = 0;
  String timerLabel_ = "";
  bool timerFired_ = false;
  String iconNome_, iconTexto_;
  bool iconPend_ = false;
  void pedirIcone(const char* nome, const String& texto) { iconNome_ = nome; iconTexto_ = texto; iconPend_ = true; }
  String reminders_[5];
  int reminderCount_ = 0;
  // Alarmes: timers e lembretes agendados (vários ao mesmo tempo).
  struct Alarme { bool ativo = false; bool lembrete = false; unsigned long fim = 0; String rotulo; };
  static const int kAlarmes = 6;
  Alarme alarmes_[kAlarmes];
  bool addAlarme(bool lembrete, unsigned long ms, const String& rotulo);
  int contaAlarmes(bool lembrete) const;
  unsigned long cronoInicio_ = 0;
  bool cronoAtivo_ = false;
  bool parseCalc(const String& s, double& out);
  bool parseTimer(const String& s, unsigned long& ms, String& label);
};
