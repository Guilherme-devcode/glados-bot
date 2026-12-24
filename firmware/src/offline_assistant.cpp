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

// ---------- NLU ----------
static String fmtDur(long seg) {
  if (seg < 0) seg = 0;
  long h = seg / 3600, m = (seg % 3600) / 60, s = seg % 60;
  String o;
  if (h) o += String(h) + (h == 1 ? " hora" : " horas");
  if (m) { if (o.length()) o += " e "; o += String(m) + (m == 1 ? " minuto" : " minutos"); }
  if (s && !h) { if (o.length()) o += " e "; o += String(s) + (s == 1 ? " segundo" : " segundos"); }
  if (!o.length()) o = "0 segundos";
  return o;
}

static String fmtNum(double v) {
  char buf[40];
  snprintf(buf, sizeof(buf), "%.6g", v);
  String o(buf);
  o.replace('.', ',');
  return o;
}

nlu::Contexto OfflineAssistant::contexto() {
  nlu::Contexto c;
  time_t t = time(nullptr);
  if (t < 1700000000) return c;  // relógio ainda não sincronizou
  struct tm tmv;
  localtime_r(&t, &tmv);
  c.segDia = tmv.tm_hour * 3600L + tmv.tm_min * 60L + tmv.tm_sec;
  c.diaSemana = tmv.tm_wday;
  c.dia = tmv.tm_mday; c.mes = tmv.tm_mon + 1; c.ano = tmv.tm_year + 1900;
  return c;
}

bool OfflineAssistant::addAlarme(bool lembrete, unsigned long ms, const String& rotulo) {
  for (int i = 0; i < kAlarmes; i++) {
    if (!alarmes_[i].ativo) {
      alarmes_[i].ativo = true; alarmes_[i].lembrete = lembrete;
      alarmes_[i].fim = millis() + ms; alarmes_[i].rotulo = rotulo;
      return true;
    }
  }
  return false;
}

int OfflineAssistant::contaAlarmes(bool lembrete) const {
  int n = 0;
  for (int i = 0; i < kAlarmes; i++) if (alarmes_[i].ativo && alarmes_[i].lembrete == lembrete) n++;
  return n;
}

bool OfflineAssistant::executar(const nlu::Resultado& r, String& reply) {
  using nlu::Tipo;
  static const char* const kDias[] = {"domingo", "segunda-feira", "terça-feira", "quarta-feira", "quinta-feira", "sexta-feira", "sábado"};
  static const char* const kMeses[] = {"janeiro", "fevereiro", "março", "abril", "maio", "junho", "julho", "agosto", "setembro", "outubro", "novembro", "dezembro"};
  switch (r.tipo) {
    case Tipo::HORA: {
      nlu::Contexto c = contexto();
      if (c.segDia < 0) { reply = GLADOS_DIZ(G_SEM_RELOGIO); return true; }
      char b[8]; snprintf(b, sizeof(b), "%02ld:%02ld", c.segDia / 3600, (c.segDia % 3600) / 60);
      reply = gladosFmt(GLADOS_DIZ(G_HORA), String(b));
      pedirIcone("relogio", String(b));
      return true;
    }
    case Tipo::DATA: {
      time_t t = time(nullptr);
      if (t < 1700000000) { reply = GLADOS_DIZ(G_SEM_RELOGIO); return true; }
      t += (time_t)(r.a > -100 ? r.a : 0) * 86400;
      struct tm tmv; localtime_r(&t, &tmv);
      String d = String(kDias[tmv.tm_wday]) + ", " + tmv.tm_mday + " de " + kMeses[tmv.tm_mon] + " de " + (tmv.tm_year + 1900);
      reply = gladosFmt(GLADOS_DIZ(G_DATA), d);
      pedirIcone("agenda", String(tmv.tm_mday) + "/" + (tmv.tm_mon + 1));
      return true;
    }
    case Tipo::DIAS_ATE: {
      time_t t = time(nullptr);
      if (t < 1700000000) { reply = GLADOS_DIZ(G_SEM_RELOGIO); return true; }
      struct tm hoje; localtime_r(&t, &hoje);
      long dias = 0;
      if (r.a == 0) {  // próximo dia da semana (hoje conta como 0)
        dias = (r.b - hoje.tm_wday + 7) % 7;
      } else {
        struct tm alvo = hoje;
        alvo.tm_hour = 12; alvo.tm_min = 0; alvo.tm_sec = 0;
        alvo.tm_mon = r.a - 1; alvo.tm_mday = r.b;
        time_t ta = mktime(&alvo);
        struct tm h12 = hoje; h12.tm_hour = 12; h12.tm_min = 0; h12.tm_sec = 0;
        time_t th = mktime(&h12);
        if (ta < th) { alvo.tm_year++; ta = mktime(&alvo); }
        dias = (long)((ta - th) / 86400);
      }
      String f = dias == 0 ? String("É hoje") : dias == 1 ? String("Falta 1 dia") : String("Faltam ") + String(dias) + " dias";
      reply = gladosFmt(GLADOS_DIZ(G_DIAS_ATE), f);
      pedirIcone("agenda", String(dias) + " DIAS");
      return true;
    }
    case Tipo::TIMER_NOVO: {
      if (r.seg <= 0) { reply = GLADOS_DIZ(G_TIMER_PEDIR); return true; }
      if (r.semRelogio) { reply = GLADOS_DIZ(G_SEM_RELOGIO); return true; }
      if (!addAlarme(false, (unsigned long)r.seg * 1000UL, r.texto)) {
        reply = "Já tenho timers demais. Cancele um, eu não sou mágica.";
        return true;
      }
      reply = gladosFmt(GLADOS_DIZ(G_TIMER_SET_FMT), fmtDur(r.seg));
      pedirIcone("timer", r.texto[0] ? String(r.texto) : fmtDur(r.seg));
      return true;
    }
    case Tipo::TIMER_STATUS: {
      unsigned long agora = millis();
      int achados = 0; unsigned long menor = 0;
      for (int i = 0; i < kAlarmes; i++)
        if (alarmes_[i].ativo && !alarmes_[i].lembrete) {
          unsigned long rest = alarmes_[i].fim > agora ? alarmes_[i].fim - agora : 0;
          if (!achados || rest < menor) menor = rest;
          achados++;
        }
      if (!achados) { reply = GLADOS_DIZ(G_TIMER_NENHUM); return true; }
      reply = gladosFmt(GLADOS_DIZ(G_TIMER_STATUS), fmtDur((long)(menor / 1000)));
      if (achados > 1) reply += String(" (") + achados + " timers rodando; este é o próximo.)";
      pedirIcone("timer", fmtDur((long)(menor / 1000)));
      return true;
    }
    case Tipo::TIMER_CANCELAR: {
      int n = 0;
      for (int i = 0; i < kAlarmes; i++) if (alarmes_[i].ativo && !alarmes_[i].lembrete) { alarmes_[i].ativo = false; n++; }
      timerEnd_ = 0;
      reply = n ? String(GLADOS_DIZ(G_TIMER_CANCELADO)) : String(GLADOS_DIZ(G_TIMER_NENHUM));
      return true;
    }
    case Tipo::LEMBRETE_NOVO: {
      if (!r.texto[0]) { reply = GLADOS_DIZ(G_LEMBRETE_PEDIR); return true; }
      if (r.seg > 0) {
        if (r.semRelogio) { reply = GLADOS_DIZ(G_SEM_RELOGIO); return true; }
        if (!addAlarme(true, (unsigned long)r.seg * 1000UL, r.texto)) {
          reply = "Agenda cheia. Cumpra alguma coisa antes de pedir mais.";
          return true;
        }
        reply = gladosFmt(GLADOS_DIZ(G_LEMBRETE_AGENDADO), fmtDur(r.seg));
      } else {
        addReminder(r.texto);
        reply = GLADOS_DIZ(G_LEMBRETE);
      }
      pedirIcone("agenda", r.texto);
      return true;
    }
    case Tipo::LEMBRETES_LISTAR: {
      String o;
      unsigned long agora = millis();
      for (int i = 0; i < kAlarmes; i++)
        if (alarmes_[i].ativo && alarmes_[i].lembrete) {
          unsigned long rest = alarmes_[i].fim > agora ? alarmes_[i].fim - agora : 0;
          if (o.length()) o += " | ";
          o += alarmes_[i].rotulo + " (em " + fmtDur((long)(rest / 1000)) + ")";
        }
      for (int i = 0; i < reminderCount_; i++) { if (o.length()) o += " | "; o += reminders_[i]; }
      reply = o.length() ? "Lembretes: " + o : String(GLADOS_DIZ(G_LEMBRETE_NENHUM));
      pedirIcone("agenda", "");
      return true;
    }
    case Tipo::LEMBRETES_LIMPAR: {
      reminderCount_ = 0;
      for (int i = 0; i < kAlarmes; i++) if (alarmes_[i].lembrete) alarmes_[i].ativo = false;
      reply = "Lembretes apagados. Fingir que não existem é uma estratégia como qualquer outra.";
      return true;
    }
    case Tipo::CRONOMETRO_INICIAR:
      cronoAtivo_ = true; cronoInicio_ = millis();
      reply = GLADOS_DIZ(G_CRONOMETRO_INICIO);
      pedirIcone("relogio", "GO");
      return true;
    case Tipo::CRONOMETRO_PARAR: {
      if (!cronoAtivo_) { reply = GLADOS_DIZ(G_CRONOMETRO_NENHUM); return true; }
      cronoAtivo_ = false;
      unsigned long ms = millis() - cronoInicio_;
      reply = gladosFmt(GLADOS_DIZ(G_CRONOMETRO_FIM), fmtDur((long)(ms / 1000)));
      pedirIcone("relogio", fmtDur((long)(ms / 1000)));
      return true;
    }
    case Tipo::CALCULO:
      if (r.n1 != r.n1) { reply = GLADOS_DIZ(G_CALCULO_INVALIDO); return true; }
      reply = gladosFmt(GLADOS_DIZ(G_CALCULO), fmtNum(r.n1));
      return true;
    case Tipo::CONVERSAO:
      reply = gladosFmt(GLADOS_DIZ(G_CONVERSAO), fmtNum(r.n1) + " " + nlu::nomeUnidade(r.a) + " = " + fmtNum(r.n2) + " " + nlu::nomeUnidade(r.b));
      return true;
    case Tipo::SORTEIO:
      reply = gladosFmt(GLADOS_DIZ(G_SORTEIO), String(random(r.a, r.b + 1)));
      pedirIcone("dado", "");
      return true;
    case Tipo::ESCOLHER: {
      String op[8]; int n = 0;
      String t = r.texto;
      while (n < 8 && t.length()) {
        int p = t.indexOf('|');
        op[n++] = p < 0 ? t : t.substring(0, p);
        if (p < 0) break;
        t = t.substring(p + 1);
      }
      if (n < 2) { reply = GLADOS_DIZ(G_CALCULO_INVALIDO); return true; }
      reply = gladosFmt(GLADOS_DIZ(G_ESCOLHA), op[random(n)]);
      pedirIcone("moeda", "");
      return true;
    }
    case Tipo::CARA_COROA:
      reply = gladosFmt(GLADOS_DIZ(G_CARA_COROA), random(2) ? "cara" : "coroa");
      pedirIcone("moeda", "");
      return true;
    case Tipo::SENHA: {
      static const char alfa[] = "abcdefghijkmnopqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789!@#$%&*";
      int n = r.a < 6 ? 12 : (r.a > 40 ? 40 : r.a);
      String p;
      for (int i = 0; i < n; i++) p += alfa[random(sizeof(alfa) - 1)];
      reply = gladosFmt(GLADOS_DIZ(G_SENHA), p);  // só vai pela Serial; o OLED mostra só o cadeado
      pedirIcone("cadeado", "");
      return true;
    }
    case Tipo::PIADA: reply = GLADOS_DIZ(G_PIADA); return true;
    case Tipo::CURIOSIDADE: reply = GLADOS_DIZ(G_CURIOSIDADE); pedirIcone("lampada", ""); return true;
    case Tipo::QUEM_VOCE: reply = GLADOS_DIZ(G_QUEM_VOCE); return true;
    case Tipo::AJUDA: reply = GLADOS_DIZ(G_AJUDA); return true;
    case Tipo::BOLO: reply = GLADOS_DIZ(G_BOLO); return true;
    case Tipo::OBRIGADO: reply = GLADOS_DIZ(G_OBRIGADO); return true;
    case Tipo::DESPEDIDA: reply = GLADOS_DIZ(G_DESPEDIDA); return true;
    default: return false;
  }
}

void OfflineAssistant::tick(unsigned long now) {
  for (int i = 0; i < kAlarmes; i++) {
    if (alarmes_[i].ativo && (long)(now - alarmes_[i].fim) >= 0) {
      alarmes_[i].ativo = false;
      if (alarmes_[i].lembrete) {
        Serial.println(String("Lembrete: ") + alarmes_[i].rotulo);
        pedirIcone("agenda", alarmes_[i].rotulo);
      } else {
        Serial.println(GLADOS_DIZ(G_TIMER_FIM));
        pedirIcone("sino", alarmes_[i].rotulo.length() ? alarmes_[i].rotulo : String("TIMER"));
      }
      break;  // um aviso por tick; os outros saem no próximo
    }
  }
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
  return false;  // não é uma intenção local: comandos.cpp tenta a ponte, depois o fallback
}
