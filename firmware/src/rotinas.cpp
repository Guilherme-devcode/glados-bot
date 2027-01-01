// rotinas.cpp — o que acontece sozinho: ícones, avisos, marcos, pomodoro,
// reunião, madrugada e falas espontâneas.
#include "app.h"
#include "fala.h"
#include "jogos.h"
#include "voz_cliente.h"

feat::Pomodoro pomo;
feat::Reuniao reuniao;
static unsigned long proximoAmbiente = 0;
static int ultimoMarco = 0;
static bool afinidadeAvisada = false;
static bool madrugadaFalou = false;
static Emotion emocaoAnterior = Emotion::NEUTRA;
static unsigned long proximoIdle = 0;
int brilhoPct = 100;

// ---------- ícones no lugar do olho ----------
// No modo pet (dois olhinhos) os ícones ficam de fora.
bool mostrarIcone(const char* nome, const String& texto) {
  if (modo == MODO_PET) return false;
  return eye.showIcon(nome, texto.length() ? texto.c_str() : nullptr);
}

// Ícone espontâneo: combina com a hora quando o relógio já sincronizou.
static void iconeAmbiente() {
  static const char* geral[] = {"lampada", "estrela", "musica", "coracao", "zzz", "raio"};
  float h = icons::clockNow();
  if (h >= 0) {
    int hr = (int)(h / 3600.0f);
    if (hr >= 5 && hr < 11) { if (random(3) == 0) { mostrarIcone("sol"); return; } }
    else if (hr >= 12 && hr < 15) { if (random(3) == 0) { mostrarIcone("cafe"); return; } }
    else if (hr >= 22 || hr < 5) { if (random(2) == 0) { mostrarIcone("lua"); return; } }
  }
  mostrarIcone(geral[random(6)]);
}

bool silencio() { return reuniao.ativa; }

void falarSe(const String& t) { if (!silencio()) falar(t); }

void reagirElogio() {
  emotions.trigger(EmotionTrigger::ELOGIO);
  if (memory.affinity() > 50) emotions.setEmotion(Emotion::APAIXONADA);
}

static void gestoPorEmocao(Emotion e) {
  switch (e) {
    case Emotion::BRAVA: gimbal.gesture(GimbalGesture::TREMER); break;
    case Emotion::FELIZ:
    case Emotion::APAIXONADA: gimbal.gesture(GimbalGesture::ANIMADA); break;
    case Emotion::CONVENCIDA: gimbal.gesture(GimbalGesture::DESPREZO); break;
    case Emotion::CARINHOSA: gimbal.gesture(GimbalGesture::CONCORDAR); break;
    case Emotion::TRISTE:
    case Emotion::ENTEDIADA: gimbal.gesture(GimbalGesture::SUSPIRO); break;
    case Emotion::SONOLENTA: gimbal.gesture(GimbalGesture::CAIR); break;
    case Emotion::ASSUSTADA: gimbal.gesture(GimbalGesture::SUSTO); break;
    case Emotion::SURPRESA: gimbal.gesture(GimbalGesture::PULO); break;
    case Emotion::TONTA: gimbal.gesture(GimbalGesture::NEGAR); break;
    case Emotion::DESCONFIADA: gimbal.gesture(GimbalGesture::DUVIDA); break;
    case Emotion::FESTEIRA: gimbal.gesture(GimbalGesture::ANIMADA); break;
    case Emotion::RINDO: gimbal.gesture(GimbalGesture::ANIMADA); break;
    case Emotion::MARAVILHADA: gimbal.gesture(GimbalGesture::CURIOSA); break;
    case Emotion::DESCOLADA: gimbal.gesture(GimbalGesture::CONCORDAR); break;
    case Emotion::CHOROSA: gimbal.gesture(GimbalGesture::SUSPIRO); break;
    case Emotion::ENVERGONHADA: gimbal.gesture(GimbalGesture::DUVIDA); break;
    case Emotion::CURIOSA: gimbal.gesture(GimbalGesture::CURIOSA); break;
    default: break;
  }
}

void pomodoroEvento(feat::Pomodoro::Evento ev) {
  using E = feat::Pomodoro;
  if (ev == E::INICIO_FOCO) {
    mostrarIcone("timer", String("FOCO ") + pomo.focoMin);
    falarSe(gladosFmt(GLADOS_DIZ(G_POMO_INICIO), String(pomo.focoMin)));
  } else if (ev == E::INICIO_PAUSA) {
    mostrarIcone("cafe", "PAUSA");
    falarSe(gladosFmt(GLADOS_DIZ(G_POMO_PAUSA), String(pomo.pausaMin)));
  } else if (ev == E::INICIO_PAUSA_LONGA) {
    mostrarIcone("cafe", "PAUSA LONGA");
    emotions.trigger(EmotionTrigger::SUCESSO);
    falarSe(gladosFmt(GLADOS_DIZ(G_POMO_LONGA), String(pomo.longaMin)));
  }
}

void iniciarReuniao(unsigned minutos) {
  reuniao.start(millis(), minutos);
  mostrarIcone("agenda", String("REUNIAO ") + (minutos ? minutos : 30) + " MIN");
  falar(gladosFmt(GLADOS_DIZ(G_REUNIAO_INICIO), String(minutos ? minutos : 30)));
  eye.setLook(-8, 3);
}

void rotinasBegin() {
  proximoAmbiente = millis() + 120000;
  ultimoMarco = memory.interactionCount() / 25;
  afinidadeAvisada = memory.affinity() > 20;
}

// Com algo em andamento ela não dorme; se já dormia (voz, reunião pela rede), acorda.
static void sonecaTick() {
  if (jogosAtivo() || pomo.ativo() || reuniao.ativa || vozEstado() != VozEstado::PARADA || vozFalando() ||
      ponteTrabalhando() || ponte.aguardandoConfirmacao())
    emotions.despertar();
}

// Só manda o comando quando o valor muda: ele divide o I2C com os quadros.
static void brilhoTick(bool madrugada) {
  static int enviado = -1;
  const int pct = feat::brilhoAlvo(brilhoPct, emotions.dormindo(), madrugada);
  if (pct == enviado) return;
  enviado = pct;
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command((uint8_t)(pct * 255 / 100));
}

// Sozinha e acordada, de vez em quando ela mexe a cabeça por conta própria.
static void inquietaTick(unsigned long agora) {
  static unsigned long proximo = 45000;
  if ((long)(agora - proximo) < 0) return;
  proximo = agora + random(25000, 75000);
  if (silencio() || jogosAtivo() || emotions.dormindo() || eye.isSpeaking() || eye.iconActive() || gimbal.gesturing() ||
      vozEstado() != VozEstado::PARADA || ponteTrabalhando()) return;
  switch (emotions.current()) {
    case Emotion::BRAVA: gimbal.gesture(GimbalGesture::DESPREZO); break;
    case Emotion::TRISTE: gimbal.gesture(GimbalGesture::SUSPIRO); break;
    case Emotion::SONOLENTA: eye.bocejar(); gimbal.gesture(GimbalGesture::BOCEJO); break;
    case Emotion::ENTEDIADA: gimbal.gesture(random(2) ? GimbalGesture::SUSPIRO : GimbalGesture::PROCURAR); break;
    default: {
      static const GimbalGesture g[] = {GimbalGesture::PROCURAR, GimbalGesture::CURIOSA, GimbalGesture::DUVIDA, GimbalGesture::ESPREGUICAR};
      gimbal.gesture(g[random(4)]);
    }
  }
}

void rotinasTick(unsigned long agora) {
  inquietaTick(agora);
  // Ícones pedidos fora de uma conversa: fim de timer, avisos de rede.
  {
    String in, it;
    if (offline.takeIcon(in, it)) { emotions.despertar(); mostrarIcone(in.c_str(), it); }
    bool comentar = notifier.comentar();
    if (notifier.take(in, it)) {
      if (!mostrarIcone(in.c_str(), it)) mostrarIcone("sino", it);
      emotions.trigger(EmotionTrigger::NOVIDADE);
      if (comentar && !silencio()) {
        if (in == "pr") falar(GLADOS_DIZ(G_PR_NOVO));
        else if (in == "ok") { emotions.trigger(EmotionTrigger::SUCESSO); falar(GLADOS_DIZ(G_CI_OK)); }
        else if (in == "erro") { emotions.trigger(EmotionTrigger::FALHA); falar(GLADOS_DIZ(G_CI_FALHA)); }
        else if (in == "chat" || in == "moeda" || in == "email") falar(GLADOS_DIZ(G_LEAD));
      }
    }
  }
  // Marcos: a cada 25 interações um troféu; a primeira vez que a afinidade passa de 20, um coração.
  if (memory.interactionCount() / 25 > ultimoMarco) {
    ultimoMarco = memory.interactionCount() / 25;
    mostrarIcone("trofeu", String(memory.interactionCount()) + " conversas");
  }
  if (!afinidadeAvisada && memory.affinity() > 20) {
    afinidadeAvisada = true;
    mostrarIcone("coracao");
  }
  // Pomodoro e modo reunião
  pomodoroEvento(pomo.tick(agora));
  if (reuniao.tick(agora)) {
    mostrarIcone("sino", "REUNIAO FIM");
    falar(GLADOS_DIZ(G_REUNIAO_FIM));
  }
  { int min; if (notifier.takeMeeting(min)) iniciarReuniao((unsigned)min); }
  sonecaTick();
  // Madrugada: uma vez por noite, ela manda você dormir (se já não dorme ela).
  {
    float h = icons::clockNow();
    bool mad = h >= 0 && feat::ehMadrugada((int)(h / 3600.0f));
    if (mad && !madrugadaFalou && !silencio() && !emotions.dormindo() && !eye.isSpeaking()) {
      madrugadaFalou = true;
      mostrarIcone("lua", "HORA DE DORMIR");
      falar(GLADOS_DIZ(G_MADRUGADA));
    }
    if (h >= 0 && !mad) madrugadaFalou = false;
    brilhoTick(mad);
  }
  // De vez em quando, sozinha, um ícone no lugar do olho (só se estiver quieta).
  if (AMBIENT_ICON_MIN_MS > 0 && agora >= proximoAmbiente) {
    proximoAmbiente = agora + random(AMBIENT_ICON_MIN_MS, AMBIENT_ICON_MAX_MS);
    if (!silencio() && !jogosAtivo() && !emotions.dormindo() && !eye.iconActive() && !eye.isSpeaking()) iconeAmbiente();
  }

  // Fala espontânea: quando o tédio chega, ela comenta; e de tempos em
  // tempos, enquanto continuar entediada. Só no modo GLaDOS. Com o PC ligado, quem
  // puxa conversa é o app, em voz alta, e é lá que vale o "cala a boca".
  if (!ponte.pronta() && !jogosAtivo() && modo == MODO_GLADOS && !silencio() && emotions.current() == Emotion::ENTEDIADA) {
    if (emocaoAnterior != Emotion::ENTEDIADA) {
      proximoIdle = agora + 2000;
    }
    if (agora >= proximoIdle) {
      falarCom(GLADOS_DIZ(G_IDLE), fala::Prioridade::BAIXA);
      eye.setExpression(emotions.eyeExpression());
      proximoIdle = agora + random(90000, 180000);
    }
  }
  if (emotions.current() != emocaoAnterior) gestoPorEmocao(emotions.current());
  emocaoAnterior = emotions.current();
}
