#pragma once
// notifier.h — avisos de fora que viram ícones no lugar do olho.
//
// 1) HTTP: GET/POST http://<ip-do-robo>/notify?token=...&icon=pr&text=PR 42
//    (só liga se NOTIFY_TOKEN estiver definido em secrets.h).
//    Exemplo, de um workflow do GitHub Actions ou de um curl:
//      curl "http://192.168.0.50/notify?token=SENHA&icon=foguete&text=deploy ok"
// 2) GitHub: se GITHUB_REPO estiver definido, consulta os PRs abertos e
//    mostra o ícone "pr" quando aparece um número novo.
// Tudo não bloqueante o bastante para um robô de mesa (a consulta ao
// GitHub leva ~1 s a cada GITHUB_POLL_MS). Sem Wi-Fi, não faz nada.
#include <Arduino.h>

class Notifier {
 public:
  void begin();                 // chame depois de conectar ao Wi-Fi
  void tick(unsigned long now);
  // true uma vez por aviso pendente.
  bool take(String& icone, String& texto);
  // true uma vez, quando chegou /notify?...&meeting=<minutos> (modo reunião).
  bool takeMeeting(int& minutos);
  // true se o aviso pediu para ela comentar (say=1) ou veio do GitHub.
  bool comentar() const { return comentar_; }

 private:
  bool ativo_ = false;
  bool pend_ = false;
  bool comentar_ = false;
  int meetMin_ = 0;
  String icone_, texto_;
  long ultimoPr_ = -1;
  unsigned long proximaConsulta_ = 0;
  String ultimoRun_;  // ids de run passam de 2^31: compara como texto
  void consultarGithub();
  void consultarRuns();
};
