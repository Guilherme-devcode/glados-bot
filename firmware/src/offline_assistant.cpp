// offline_assistant.cpp — intenções locais, sem internet.
#include "offline_assistant.h"
#include <time.h>
#include "personality.h"

OfflineAssistant::OfflineAssistant() {}

static String horaAgora() {
  time_t t = time(nullptr);
  struct tm tmv;
  localtime_r(&t, &tmv);
  char buf[6];
  strftime(buf, sizeof(buf), "%H:%M", &tmv);
  return String(buf);
}

static String dataHoje() {
  time_t t = time(nullptr);
  struct tm tmv;
  localtime_r(&t, &tmv);
  char buf[64];
  strftime(buf, sizeof(buf), "%d/%m/%Y", &tmv);
  return String(buf);
}

bool OfflineAssistant::parseCalc(const String& s, double& out) {
  // Aceita "quanto é 12 * 8", "2+3", "10 / 2" — um operador só.
  int opPos = -1;
  char op = 0;
  for (int i = 1; i < (int)s.length(); i++) {
    char c = s[i];
    if (c == '+' || c == '-' || c == '*' || c == 'x' || c == '/') {
      opPos = i;
      op = c;
      break;
    }
  }
  if (opPos < 0) return false;
  double a = s.substring(0, opPos).toDouble();
  // Extrai o segundo número depois do operador.
  String resto = s.substring(opPos + 1);
  resto.trim();
  double b = resto.toDouble();
  if (op == 'x') op = '*';
  switch (op) {
    case '+': out = a + b; break;
    case '-': out = a - b; break;
    case '*': out = a * b; break;
    case '/':
      if (b == 0) return false;
      out = a / b;
      break;
    default: return false;
  }
  return true;
}

bool OfflineAssistant::parseTimer(const String& s, unsigned long& ms,
                                  String& label) {
  // "timer 5 minutos", "timer 30 segundos", "alarme 1 hora"
  int num = -1;
  for (int i = 0; i < (int)s.length(); i++) {
    if (isDigit(s[i])) {
      num = s.substring(i).toInt();
      break;
    }
  }
  if (num <= 0) return false;
  if (s.indexOf("hora") >= 0) ms = (unsigned long)num * 3600000UL;
  else if (s.indexOf("minuto") >= 0) ms = (unsigned long)num * 60000UL;
  else if (s.indexOf("segundo") >= 0) ms = (unsigned long)num * 1000UL;
  else ms = (unsigned long)num * 60000UL;  // sem unidade: minutos
  label = s;
  return true;
}

String OfflineAssistant::timerStatus() const {
  if (!timerActive()) return GLADOS_DIZ(G_TIMER_NENHUM);
  unsigned long resto = (timerEnd_ - millis()) / 1000;
  return "Timer ativo: faltam " + String(resto) + " segundos. Não se preocupe, eu aviso. Talvez.";
}

void OfflineAssistant::addReminder(const String& text) {
  if (reminderCount_ < 5) reminders_[reminderCount_++] = text;
  else {  // fila cheia: descarta o mais antigo
    for (int i = 1; i < 5; i++) reminders_[i - 1] = reminders_[i];
    reminders_[4] = text;
  }
}

String OfflineAssistant::reminders() const {
  if (reminderCount_ == 0) return GLADOS_DIZ(G_LEMBRETE_NENHUM);
  String out = "Lembretes: ";
  for (int i = 0; i < reminderCount_; i++) {
    if (i) out += " | ";
    out += reminders_[i];
  }
  return out;
}

void OfflineAssistant::tick(unsigned long now) {
  if (timerActive() && !timerFired_ && now >= timerEnd_) {
    timerFired_ = true;
    timerEnd_ = 0;
    Serial.println(GLADOS_DIZ(G_TIMER_FIM));
    pedirIcone("sino", timerLabel_.length() ? timerLabel_ : String("TIMER"));
  }
}

bool OfflineAssistant::takeIcon(String& nome, String& texto) {
  if (!iconPend_) return false;
  nome = iconNome_; texto = iconTexto_; iconPend_ = false;
  return true;
}

bool OfflineAssistant::handle(const String& input, String& reply) {
  String s = input;
  s.toLowerCase();
  s.trim();

  if (s.indexOf("que horas") >= 0 || s == "hora" || s.indexOf("horas sao") >= 0) {
    reply = gladosFmt(GLADOS_DIZ(G_HORA), horaAgora());
    pedirIcone("relogio", "");
    return true;
  }
  if (s.indexOf("que dia") >= 0 || s.indexOf("data de hoje") >= 0) {
    reply = gladosFmt(GLADOS_DIZ(G_DATA), dataHoje());
    return true;
  }
  if (s.startsWith("timer") || s.startsWith("alarme")) {
    unsigned long ms;
    String label;
    if (parseTimer(s, ms, label)) {
      timerEnd_ = millis() + ms;
      timerFired_ = false;
      timerLabel_ = label;
      pedirIcone("timer", label);
      reply = GLADOS_DIZ(G_TIMER_SET);
      return true;
    }
    reply = "Diga quanto tempo, por exemplo: timer 5 minutos.";
    return true;
  }
  if (s == "timer" || s.indexOf("status do timer") >= 0) {
    reply = timerStatus();
    return true;
  }
  if (s.startsWith("lembrete ")) {
    addReminder(input.substring(9));
    pedirIcone("agenda", input.substring(9));
    reply = GLADOS_DIZ(G_LEMBRETE);
    return true;
  }
  if (s == "lembretes" || s.indexOf("meus lembretes") >= 0) {
    reply = reminders();
    pedirIcone("agenda", "");
    return true;
  }
  if (s.indexOf("quem e voce") >= 0 || s.indexOf("quem é você") >= 0 ||
      s.indexOf("se apresente") >= 0) {
    reply = GLADOS_DIZ(G_QUEM_VOCE);
    return true;
  }
  if (s.indexOf("piada") >= 0) {
    reply = GLADOS_DIZ(G_PIADA);
    return true;
  }
  if (s.indexOf("clima") >= 0 || s.indexOf("tempo la fora") >= 0 ||
      s.indexOf("vai chover") >= 0) {
    // TODO: clima precisa de internet (API de previsão + cidade).
    // Não inventar previsão é uma decisão, não uma falha.
    reply = GLADOS_DIZ(G_CLIMA);
    return true;
  }
  if (s.indexOf("quanto e") >= 0 || s.indexOf("quanto é") >= 0 ||
      s.indexOf("calcule") >= 0) {
    String expr = s;
    expr.replace("quanto e", "");
    expr.replace("quanto é", "");
    expr.replace("calcule", "");
    expr.trim();
    double out;
    if (parseCalc(expr, out)) {
      char buf[32];
      snprintf(buf, sizeof(buf), "%g", out);
      reply = gladosFmt(GLADOS_DIZ(G_CALCULO), String(buf));
      return true;
    }
    reply = GLADOS_DIZ(G_CALCULO_INVALIDO);
    return true;
  }
  if (s.indexOf("obrigad") >= 0) {
    reply = GLADOS_DIZ(G_OBRIGADO);
    return true;
  }
  if (s.indexOf("bolo") >= 0) {
    reply = GLADOS_DIZ(G_BOLO);
    return true;
  }
  return false;  // não é uma intenção local: main tenta LLM, depois fallback
}
