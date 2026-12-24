#pragma once
// notifier.h — avisos de fora que viram ícones no lugar do olho.
//
// 1) HTTP: POST http://<ip-do-robo>/notify assinado com a chave da ponte
//    (formato em notify_proto.h; no PC, use tools/notificar.py). Só escuta
//    depois que o robô tem chave ("ponte chave <hex>") e Wi-Fi.
// 2) GitHub: se GITHUB_REPO estiver definido, consulta os PRs abertos e as
//    execuções do Actions a cada GITHUB_POLL_MS, pela tarefa HTTP.
// Nada bloqueia o loop(). Sem Wi-Fi, não faz nada.
#include <Arduino.h>
#include "http_tarefa.h"

class Notifier {
 public:
  void begin();                 // a rede pode subir depois: o tick() cuida disso
  void tick(unsigned long now);
  // true uma vez por aviso pendente.
  bool take(String& icone, String& texto);
  // true uma vez, quando chegou um aviso com "meeting": <minutos> (modo reunião).
  bool takeMeeting(int& minutos);
  // true se o próximo aviso pede para ela comentar ("say": true) ou veio do GitHub.
  bool comentar() const { return n_ > 0 && fila_[ini_].comentar; }

  void aoResposta(const HttpResposta& r);  // chamado pelo rede.cpp

 private:
  struct Aviso { char icone[24]; char texto[64]; bool comentar; };
  static const int FILA = 4;
  Aviso fila_[FILA];
  int ini_ = 0, n_ = 0;
  int meetMin_ = 0;

  unsigned long proximaConsulta_ = 0;
  long ultimoPr_ = -1;
  char ultimaExec_[24] = "";

  void empurrar(const char* icone, const char* texto, bool comentar);
  void servir(unsigned long now);
  void responder();
  bool aplicar(const char* json, size_t n);
};
