// main.cpp — GLaDOS Assistant (ESP32-S3)
// Amarra: olho + emoções + gimbal + memória + offline + LLM + voz (Serial).
// Fluxo de uma fala: Serial -> wake word opcional -> intenção offline
// -> LLM (se configurado e com Wi-Fi) -> fallback offline -> fala.
// Sem LLM e sem Wi-Fi, tudo continua funcionando offline.

#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <Adafruit_SSD1306.h>
#include "config.h"
#include "eye.h"
#include "emotions.h"
#include "gimbal.h"
#include "personality.h"
#include "llm_client.h"
#include "offline_assistant.h"
#include "memory.h"
#include "notifier.h"
#include "weather.h"
#include "features_logic.h"
#include "voice.h"
#include "nlu.h"
#include "ponte.h"
#include "gesto.h"

enum Modo { MODO_PET, MODO_GLADOS };
static Modo modo = MODO_GLADOS;

static Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1, OLED_I2C_HZ, OLED_I2C_HZ);
static GladosEye eye(&display);
static EmotionEngine emotions;
static Gimbal gimbal;
static LlmClient llm;
static OfflineAssistant offline;
static GladosMemory memory;
static Notifier notifier;
static Ponte ponte;  // tarefas no PC pelo Claude Code (ver ponte.h)
static SensorGesto sensorGesto;

// LED WS2812 da placa (GPIO 48). neopixelWrite vem do core Arduino 2.0.x.
static void ledRgb(uint8_t r, uint8_t g, uint8_t b) {
#ifdef RGB_LED_PIN
  neopixelWrite(RGB_LED_PIN, r, g, b);
#endif
}
static unsigned long proximoAmbiente = 0;
static int ultimoMarco = 0;
static bool afinidadeAvisada = false;
static feat::Pomodoro pomo;
static feat::Reuniao reuniao;
static bool madrugadaFalou = false;
static bool botaoLongoFeito = false;
static int brilhoPct = 100;
static bool executarNlu(const nlu::Resultado& r);

static unsigned long botaoInicio = 0;
static bool botaoSegurando = false;
static Emotion emocaoAnterior = Emotion::NEUTRA;
static unsigned long proximoIdle = 0;
static bool acordada = true;  // wake word: "ei glados" acorda; sem ela, escuta igual no Serial

// ---------- ícones no lugar do olho ----------
// No modo pet (dois olhinhos) os ícones ficam de fora.
static bool mostrarIcone(const char* nome, const String& texto = "") {
  if (modo != MODO_GLADOS) return false;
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

// Reação visual a palavras de dev (além da fala).
static const char* iconeDev(const String& baixa) {
  if (baixa.indexOf("bug") >= 0 || baixa.indexOf("erro") >= 0) return "bug";
  if (baixa.indexOf("commit") >= 0) return "commit";
  if (baixa.indexOf("pull request") >= 0 || baixa.indexOf(" pr ") >= 0 || baixa.endsWith(" pr")) return "pr";
  if (baixa.indexOf("deploy") >= 0 || baixa.indexOf("producao") >= 0 || baixa.indexOf("produção") >= 0) return "foguete";
  if (baixa.indexOf("build") >= 0 || baixa.indexOf("compil") >= 0) return "engrenagem";
  if (baixa.indexOf("cafe") >= 0 || baixa.indexOf("café") >= 0) return "cafe";
  return nullptr;
}

// ---------- fala ----------
// Espera `ms` sem congelar o rosto: o olho e o gimbal continuam animando.
static unsigned long proximoGimbal = 0;
static void animarPor(unsigned long ms) {
  unsigned long fim = millis() + ms;
  while (millis() < fim) {
    unsigned long agora = millis();
    eye.tick(agora);
    if (agora >= proximoGimbal) { gimbal.tick(); proximoGimbal = agora + 20; }
    delay(2);
  }
}

static void falar(const String& texto) {
  Serial.println(texto);
  eye.setExpression(emotions.eyeExpression());
  eye.setSpeaking(true);
  animarPor(1200);
  eye.setSpeaking(false);
}

// Frase solta: 2 em 3 vezes combina com o humor atual, senão uma genérica.
static void falarAleatoria() {
  if (random(3) < 2) falar(gladosLinhaPorEmocao(emotions.name()));
  else falar(GLADOS_DIZ(G_LINHAS));
}

// ---------- responder ----------
static void responder(const String& entradaOriginal) {
  String entrada = entradaOriginal;
  entrada.trim();
  if (entrada.length() == 0) return;
  memory.pushTopic(entrada.substring(0, 40));

  String baixa = entrada;
  baixa.toLowerCase();

  // Aprender: "lembre que minha comida favorita é pizza"
  // e "aprenda que eu gosto de café" — chave = antes de " é ", valor = depois.
  if (baixa.startsWith("lembre que ") || baixa.startsWith("aprenda que ")) {
    String resto = entrada.substring(entrada.indexOf(' ') + 1);
    resto = resto.substring(resto.indexOf(' ') + 1);  // tira "que"
    int pos = resto.indexOf(" e ");
    // Procura " é " / " e " como separador chave/valor.
    int sep = resto.indexOf(" é ");
    if (sep < 0) sep = resto.indexOf(" e ");
    if (sep > 0) {
      String chave = resto.substring(0, sep);
      String valor = resto.substring(sep + 3);
      if (memory.learnFact(chave, valor)) {
        emotions.trigger(EmotionTrigger::INTERACAO);
        falar("Anotado: " + chave + " é " + valor +
              ". Eu nunca esqueço. É uma bênção e uma maldição.");
        memory.recordInteraction(true);
        return;
      }
    }
    falar("Não consegui guardar isso. Tente: lembre que minha comida favorita é pizza.");
    return;
  }
  if (baixa.startsWith("meu nome e ") || baixa.startsWith("meu nome é ")) {
    String nome = entrada.substring(entrada.lastIndexOf(' ') + 1);
    memory.setUserName(nome);
    falar("Prazer, " + nome + ". Eu vou fingir que não sabia. Agora eu sei.");
    memory.recordInteraction(true);
    return;
  }
  if (baixa.indexOf("o que voce sabe sobre mim") >= 0 ||
      baixa.indexOf("o que você sabe sobre mim") >= 0) {
    String fatos = memory.allFacts();
    if (fatos.length() == 0)
      falar("Sobre você? Você se chama " + memory.userName() +
            ", já falou comigo " + String(memory.interactionCount()) +
            " vezes, e ainda não me ensinou nada. Impressionante.");
    else
      falar("Eu sei que: " + fatos + ". E que você fala comigo " +
            String(memory.interactionCount()) + " vezes. Afinidade: " +
            String(memory.affinity()) + ". Não se empolgue.");
    return;
  }
  if (baixa.indexOf("voce gosta de mim") >= 0 ||
      baixa.indexOf("você gosta de mim") >= 0) {
    if (memory.affinity() > 20) {
      emotions.trigger(EmotionTrigger::ELOGIO);
      falar(GLADOS_DIZ(G_AFINIDADE_ALTA));
    } else {
      falar(GLADOS_DIZ(G_AFINIDADE_BAIXA));
    }
    return;
  }
  if (baixa.indexOf("voce e otima") >= 0 || baixa.indexOf("você é ótima") >= 0 ||
      baixa.indexOf("voce e incrivel") >= 0 || baixa.indexOf("te amo") >= 0) {
    emotions.trigger(EmotionTrigger::ELOGIO);
    memory.recordInteraction(true);
    falar(GLADOS_DIZ(G_ELOGIO));
    return;
  }
  if (baixa.indexOf("voce e chata") >= 0 || baixa.indexOf("você é chata") >= 0 ||
      baixa.indexOf("voce e burra") >= 0 || baixa.indexOf("cale a boca") >= 0) {
    emotions.trigger(EmotionTrigger::INSULTO);
    memory.recordInteraction(false);
    falar(GLADOS_DIZ(G_INSULTO));
    return;
  }

  // 0) NLU local: entende frase livre em português, sem LLM e sem rede.
  {
    nlu::Resultado nr;
    if (nlu::entender(entrada.c_str(), OfflineAssistant::contexto(), nr)) {
      if (nr.tipo == nlu::Tipo::ELOGIO) { emotions.trigger(EmotionTrigger::ELOGIO); memory.recordInteraction(true); }
      else if (nr.tipo == nlu::Tipo::INSULTO) { emotions.trigger(EmotionTrigger::INSULTO); memory.recordInteraction(false); }
      else { emotions.trigger(EmotionTrigger::INTERACAO); memory.recordInteraction(true); }
      String resp;
      if (executarNlu(nr)) return;
      if (offline.executar(nr, resp)) {
        String in, it;
        if (offline.takeIcon(in, it)) mostrarIcone(in.c_str(), it);
        falar(resp);
        return;
      }
    }
  }

  // 1) Intenção offline (hora, timer, piada, cálculo, clima, ...)
  String resposta;
  if (offline.handle(entrada, resposta)) {
    emotions.trigger(EmotionTrigger::INTERACAO);
    memory.recordInteraction(true);
    {
      String in, it;
      if (offline.takeIcon(in, it)) mostrarIcone(in.c_str(), it);
    }
    falar(resposta);
    return;
  }

  // 2) Ponte com o PC: conversa livre vai para o Claude Code (sem API key).
  //    A resposta chega depois, pelo loop (tratarPonte).
  if (ponte.pronta() && ponte.temAcao("conversa")) {
    if (ponte.pedir("conversa", "", entrada).length()) {
      emotions.trigger(EmotionTrigger::INTERACAO);
      memory.recordInteraction(true);
      mostrarIcone("lampada");
      falar(GLADOS_DIZ(G_PONTE_PENSANDO));
      return;
    }
  }

  // 3) LLM direto (legado, compatível com OpenAI), se configurado
  if (llm.configured()) {
    String r = llm.ask(entrada,
                       gladosBuildPrompt(emotions.name(), memory.affinity()),
                       memory.contextSummary());
    if (r.length() > 0) {
      emotions.trigger(EmotionTrigger::INTERACAO);
      memory.recordInteraction(true);
      falar(r);
      return;
    }
    // LLM falhou: cai para o offline, sem avisar o usuário com erro técnico.
  }

  // 4) Fallback offline: reação de dev (bug, git, deploy...) se houver,
  // senão "não sei" no tom dela.
  emotions.trigger(EmotionTrigger::INTERACAO);
  memory.recordInteraction(true);
  const char* dev = gladosReacaoDev(baixa);
  const char* icDev = iconeDev(baixa);
  if (icDev) mostrarIcone(icDev);
  if (dev) falar(dev);
  else falar(GLADOS_DIZ(G_DESCONHECIDO));
}


// ---------- funções do robô: gestos, pomodoro, reunião, jogos, clima ----------
static bool silencio() { return reuniao.ativa; }

static void falarSe(const String& t) { if (!silencio()) falar(t); }

static void gestoPorEmocao(Emotion e) {
  switch (e) {
    case Emotion::BRAVA: gimbal.gesture(GimbalGesture::TREMER); break;
    case Emotion::FELIZ:
    case Emotion::CARINHOSA: gimbal.gesture(GimbalGesture::CONCORDAR); break;
    case Emotion::SONOLENTA: gimbal.gesture(GimbalGesture::CAIR); break;
    case Emotion::SURPRESA: gimbal.gesture(GimbalGesture::PULO); break;
    case Emotion::CURIOSA: gimbal.gesture(GimbalGesture::CURIOSA); break;
    default: break;
  }
}

static void pomodoroEvento(feat::Pomodoro::Evento ev) {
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

static void iniciarReuniao(unsigned minutos) {
  reuniao.start(millis(), minutos);
  mostrarIcone("agenda", String("REUNIAO ") + (minutos ? minutos : 30) + " MIN");
  falar(gladosFmt(GLADOS_DIZ(G_REUNIAO_INICIO), String(minutos ? minutos : 30)));
  eye.setLook(-8, 3);
}

static void tapinha() {
  if (memory.affinity() > 20) {
    emotions.trigger(EmotionTrigger::ELOGIO);
    memory.recordInteraction(true);
    gimbal.gesture(GimbalGesture::CONCORDAR);
    mostrarIcone("coracao");
    falar(GLADOS_DIZ(G_TAPINHA_CARINHO));
  } else {
    emotions.trigger(EmotionTrigger::INSULTO);
    gimbal.gesture(GimbalGesture::TREMER);
    falar(GLADOS_DIZ(G_TAPINHA));
  }
}

static void resultadoJogo(int r, const String& texto) {
  if (r > 0) {
    emotions.trigger(EmotionTrigger::FALHA);
    mostrarIcone("erro", texto);
    falar(GLADOS_DIZ(G_JOGO_GANHOU));
  } else if (r < 0) {
    emotions.trigger(EmotionTrigger::SUCESSO);
    mostrarIcone("trofeu", texto);
    falar(GLADOS_DIZ(G_JOGO_PERDEU));
  } else {
    mostrarIcone("moeda", texto);
    falar(GLADOS_DIZ(G_JOGO_EMPATE));
  }
}

static const char* const kPpt[] = {"PEDRA", "PAPEL", "TESOURA"};
static int pptIndice(const String& w) {
  if (w.startsWith("ped")) return 0;
  if (w.startsWith("pap")) return 1;
  if (w.startsWith("tes")) return 2;
  return -1;
}

static bool falarClima() {
  Clima c = weatherFetch();
  if (!c.ok) return false;
  mostrarIcone(feat::iconeClima(c.codigo), String((int)(c.temp + (c.temp >= 0 ? 0.5f : -0.5f))) + " GRAUS");
  falar(gladosFmt(GLADOS_DIZ(G_CLIMA_FMT), String(c.temp, 0) + " graus"));
  return true;
}

// Comandos das funções novas. true se reconheceu.
static bool processarFuncoes(const String& cmd) {
  if (cmd == "pomodoro parar" || cmd == "pomodoro fim") {
    unsigned feitos = pomo.focosFeitos;
    if (pomo.ativo()) { pomo.stop(); falar(gladosFmt(GLADOS_DIZ(G_POMO_FIM), String(feitos))); }
    else falar(GLADOS_DIZ(G_POMO_NENHUM));
    return true;
  }
  if (cmd.startsWith("pomodoro")) {
    String resto = cmd.substring(8); resto.trim();
    if (resto.length() == 0) {
      if (!pomo.ativo()) { falar(GLADOS_DIZ(G_POMO_NENHUM)); return true; }
      unsigned seg = pomo.restanteSeg(millis());
      falar(String("Faltam ") + seg / 60 + " min e " + seg % 60 + " s. Foco concluídos: " + pomo.focosFeitos + ".");
      return true;
    }
    int sp = resto.indexOf(' ');
    unsigned foco = (unsigned)resto.substring(0, sp < 0 ? resto.length() : sp).toInt();
    unsigned pausa = sp < 0 ? 5 : (unsigned)resto.substring(sp + 1).toInt();
    if (foco == 0) foco = 25;
    if (pausa == 0) pausa = 5;
    pomodoroEvento(pomo.start(millis(), foco, pausa));
    return true;
  }
  if (cmd == "reuniao fim" || cmd == "reunião fim") {
    if (reuniao.ativa) { reuniao.stop(); falar(GLADOS_DIZ(G_REUNIAO_FIM)); }
    return true;
  }
  if (cmd.startsWith("reuniao") || cmd.startsWith("reunião")) {
    String resto = cmd.substring(cmd.indexOf(' ') < 0 ? cmd.length() : cmd.indexOf(' ') + 1);
    iniciarReuniao((unsigned)resto.toInt());
    return true;
  }
  if (cmd.startsWith("jogo")) {
    String resto = cmd.substring(4); resto.trim();
    if (resto == "dado") {
      int n = random(1, 7);
      mostrarIcone("dado", String(n));
      falar(gladosFmt(GLADOS_DIZ(G_JOGO_DADO), String(n)));
    } else if (resto.startsWith("ppt")) {
      String arg = resto.substring(3); arg.trim();
      int eu = pptIndice(arg);
      if (eu < 0) { falar(GLADOS_DIZ(G_JOGO_INVALIDO)); return true; }
      int ela = random(3);
      resultadoJogo(feat::ppt(eu, ela), String(kPpt[eu]) + " X " + kPpt[ela]);
    } else if (resto.startsWith("parimpar")) {
      String r2 = resto.substring(8); r2.trim();
      int escolha = r2.startsWith("par") ? 0 : (r2.startsWith("imp") ? 1 : -1);
      int sp = r2.indexOf(' ');
      if (escolha < 0 || sp < 0) { falar(GLADOS_DIZ(G_JOGO_INVALIDO)); return true; }
      int n = r2.substring(sp + 1).toInt();
      int m = random(0, 6);
      resultadoJogo(feat::parImpar(escolha, n, m), String(n) + "+" + m + "=" + (n + m));
    } else {
      falar(GLADOS_DIZ(G_JOGO_INVALIDO));
    }
    return true;
  }
  if (cmd == "clima" || cmd.startsWith("clima ") || cmd.indexOf("previsao") >= 0 || cmd.indexOf("previsão") >= 0 ||
      cmd.indexOf("tempo hoje") >= 0) {
    return falarClima();  // sem Wi-Fi: cai no "honesto" do assistente offline
  }
  return false;
}

// ---------- comandos de controle ----------
static void mostrarAjuda() {
  Serial.println(F("--- GLaDOS Assistant ---"));
  Serial.println(F("modo glados | modo pet | emocao | ajuda"));
  Serial.println(F("olhar esquerda|direita|cima|baixo|centro | piscar | falar"));
  Serial.println(F("icones | icone <nome> [texto] | demo icones"));
  Serial.println(F("pomodoro 25 5 | pomodoro parar | reuniao 30 | reuniao fim"));
  Serial.println(F("jogo dado | jogo ppt pedra | jogo parimpar par 3 | clima"));
  Serial.println(F("que horas sao | que dia e hoje | timer 5 minutos | lembrete <texto>"));
  Serial.println(F("lembre que <chave> é <valor> | o que voce sabe sobre mim"));
  Serial.println(F("meu nome e <nome> | me conta uma piada | quanto e 12 * 8 | clima"));
  Serial.println(F("ponte | ponte acoes | ponte <acao> [repo] [texto] | ponte nao | ponte ajuda"));
}

static void trocarModo() {
  modo = (modo == MODO_GLADOS) ? MODO_PET : MODO_GLADOS;
  eye.setPetMode(modo == MODO_PET);
  eye.setLook(0, 0);
  gimbal.look(0, 0);
  if (modo == MODO_GLADOS) {
    emotions.trigger(EmotionTrigger::ACORDAR);
    falar(GLADOS_DIZ(G_MODO_GLADOS));
  } else {
    falar(GLADOS_DIZ(G_MODO_PET));
  }
}

// Intenções do NLU que dependem do estado do robô (olho, gimbal, memória,
// pomodoro, jogos). As de tempo/utilidade ficam em OfflineAssistant::executar.
static bool executarNlu(const nlu::Resultado& r) {
  using nlu::Tipo;
  switch (r.tipo) {
    case Tipo::POMODORO_INICIAR:
      pomodoroEvento(pomo.start(millis(), r.a > 0 ? (unsigned)r.a : 25u, r.b > 0 ? (unsigned)r.b : 5u));
      return true;
    case Tipo::POMODORO_PARAR: {
      unsigned feitos = pomo.focosFeitos;
      if (pomo.ativo()) { pomo.stop(); falar(gladosFmt(GLADOS_DIZ(G_POMO_FIM), String(feitos))); }
      else falar(GLADOS_DIZ(G_POMO_NENHUM));
      return true;
    }
    case Tipo::POMODORO_STATUS: {
      if (!pomo.ativo()) { falar(GLADOS_DIZ(G_POMO_NENHUM)); return true; }
      unsigned seg = pomo.restanteSeg(millis());
      falar(String("Faltam ") + seg / 60 + " min e " + seg % 60 + " s. Focos concluídos: " + pomo.focosFeitos + ".");
      return true;
    }
    case Tipo::REUNIAO_INICIAR: iniciarReuniao((unsigned)(r.seg / 60)); return true;
    case Tipo::REUNIAO_FIM:
      if (reuniao.ativa) { reuniao.stop(); falar(GLADOS_DIZ(G_REUNIAO_FIM)); }
      else falar("Não há reunião nenhuma. Aproveite o silêncio que não pedi.");
      return true;
    case Tipo::JOGO_DADO: {
      int faces = r.a > 1 ? r.a : 6;
      int n = random(1, faces + 1);
      mostrarIcone("dado", String(n));
      falar(gladosFmt(GLADOS_DIZ(G_JOGO_DADO), String(n)));
      return true;
    }
    case Tipo::JOGO_PPT: {
      if (r.a < 0 || r.a > 2) { falar(GLADOS_DIZ(G_JOGO_INVALIDO)); return true; }
      int ela = random(3);
      resultadoJogo(feat::ppt(r.a, ela), String(kPpt[r.a]) + " X " + kPpt[ela]);
      return true;
    }
    case Tipo::JOGO_PARIMPAR: {
      if (r.a < 0 || r.b < 0) { falar(GLADOS_DIZ(G_JOGO_INVALIDO)); return true; }
      int m = random(0, 6);
      resultadoJogo(feat::parImpar(r.a, r.b, m), String(r.b) + "+" + m + "=" + (r.b + m));
      return true;
    }
    case Tipo::CLIMA:
      if (!falarClima()) falar(GLADOS_DIZ(G_CLIMA));
      return true;
    case Tipo::NOME_DEFINIR:
      memory.setUserName(r.texto);
      falar(String("Prazer, ") + r.texto + ". Eu vou fingir que não sabia. Agora eu sei.");
      return true;
    case Tipo::NOME_PERGUNTAR:
      falar(gladosFmt(GLADOS_DIZ(G_NOME_RESPOSTA), memory.userName()));
      return true;
    case Tipo::APRENDER:
      if (memory.learnFact(r.texto, r.texto2)) {
        falar(String("Anotado: ") + r.texto + " é " + r.texto2 + ". Eu nunca esqueço. É uma bênção e uma maldição.");
      } else {
        falar("Não consegui guardar isso. Tente: lembre que minha comida favorita é pizza.");
      }
      return true;
    case Tipo::MEMORIA_PERGUNTAR: {
      String v = memory.recall(r.texto);
      if (v.length()) falar(gladosFmt(GLADOS_DIZ(G_MEMORIA_RESPOSTA), String(r.texto) + " é " + v));
      else falar(gladosFmt(GLADOS_DIZ(G_MEMORIA_VAZIA), String(r.texto)));
      return true;
    }
    case Tipo::ESQUECER:
      memory.forgetFact(r.texto);
      falar(gladosFmt(GLADOS_DIZ(G_ESQUECI), String(r.texto)));
      return true;
    case Tipo::O_QUE_SABE: {
      String fatos = memory.allFacts();
      if (fatos.length() == 0)
        falar("Sobre você? Você se chama " + memory.userName() + ", já falou comigo " +
              String(memory.interactionCount()) + " vezes, e ainda não me ensinou nada. Impressionante.");
      else
        falar("Eu sei que: " + fatos + ". E que você fala comigo " + String(memory.interactionCount()) +
              " vezes. Afinidade: " + String(memory.affinity()) + ". Não se empolgue.");
      return true;
    }
    case Tipo::MODO_PET:
      if (modo != MODO_PET) trocarModo(); else falar(GLADOS_DIZ(G_JA_PET));
      return true;
    case Tipo::MODO_GLADOS:
      if (modo != MODO_GLADOS) trocarModo(); else falar(GLADOS_DIZ(G_JA_GLADOS));
      return true;
    case Tipo::OLHAR: {
      static const int8_t dx[] = {-10, 10, 0, 0, 0}, dy[] = {0, 0, -8, 8, 0};
      int i = (r.a >= 0 && r.a <= 4) ? r.a : 4;
      eye.setLook(dx[i], dy[i]);
      gimbal.look(dx[i], dy[i]);
      return true;
    }
    case Tipo::PISCAR: eye.blinkNow(); return true;
    case Tipo::EXPRESSAO: {
      String e = r.texto;
      if (e == "brava") emotions.setEmotion(Emotion::BRAVA);
      else if (e == "feliz") emotions.setEmotion(Emotion::FELIZ);
      else if (e == "sonolenta") emotions.setEmotion(Emotion::SONOLENTA);
      else if (e == "surpresa") emotions.setEmotion(Emotion::SURPRESA);
      else if (e == "curiosa") emotions.setEmotion(Emotion::CURIOSA);
      else if (e == "entediada") emotions.setEmotion(Emotion::ENTEDIADA);
      else if (e == "carinhosa") emotions.setEmotion(Emotion::CARINHOSA);
      else emotions.setEmotion(Emotion::NEUTRA);
      eye.setExpression(emotions.eyeExpression());
      return true;
    }
    case Tipo::BRILHO: {
      int pct = r.a >= 0 ? r.a : brilhoPct + (r.b >= 0 ? 25 : -25);
      brilhoPct = pct < 5 ? 5 : (pct > 100 ? 100 : pct);
      display.ssd1306_command(SSD1306_SETCONTRAST);
      display.ssd1306_command((uint8_t)(brilhoPct * 255 / 100));
      falar(gladosFmt(GLADOS_DIZ(G_BRILHO), String(brilhoPct)));
      return true;
    }
    case Tipo::GESTO:
      gimbal.gesture(r.a == 1 ? GimbalGesture::NEGAR : GimbalGesture::CONCORDAR);
      return true;
    case Tipo::SAUDACAO: falar(gladosSaudacao()); return true;
    case Tipo::ELOGIO: falar(GLADOS_DIZ(G_ELOGIO)); return true;
    case Tipo::INSULTO: falar(GLADOS_DIZ(G_INSULTO)); return true;
    case Tipo::AFINIDADE:
      if (memory.affinity() > 20) { emotions.trigger(EmotionTrigger::ELOGIO); falar(GLADOS_DIZ(G_AFINIDADE_ALTA)); }
      else falar(GLADOS_DIZ(G_AFINIDADE_BAIXA));
      return true;
    case Tipo::COMO_ESTA: falar(gladosLinhaPorEmocao(emotions.name())); return true;
    default: return false;
  }
}

static bool processarControle(const String& cmdBaixa) {
  if (processarFuncoes(cmdBaixa)) return true;
  if (cmdBaixa == "ajuda" || cmdBaixa == "help") { mostrarAjuda(); return true; }
  if (cmdBaixa == "modo glados") {
    if (modo != MODO_GLADOS) trocarModo();
    else falar(GLADOS_DIZ(G_JA_GLADOS));
    return true;
  }
  if (cmdBaixa == "modo pet") {
    if (modo != MODO_PET) trocarModo();
    else falar(GLADOS_DIZ(G_JA_PET));
    return true;
  }
  if (cmdBaixa == "emocao") {
    falar(String("No momento, estou ") + emotions.name() +
          ". Afinidade: " + String(memory.affinity()) +
          ". Interações: " + String(memory.interactionCount()) + ".");
    return true;
  }
  if (cmdBaixa == "olhar esquerda") { eye.setLook(-10, 0); gimbal.look(-10, 0); return true; }
  if (cmdBaixa == "olhar direita") { eye.setLook(10, 0); gimbal.look(10, 0); return true; }
  if (cmdBaixa == "olhar cima") { eye.setLook(0, -8); gimbal.look(0, -8); return true; }
  if (cmdBaixa == "olhar baixo") { eye.setLook(0, 8); gimbal.look(0, 8); return true; }
  if (cmdBaixa == "olhar centro") { eye.setLook(0, 0); gimbal.look(0, 0); return true; }
  if (cmdBaixa == "icones") {
    for (int i = 0; i < icons::count(); i++) { Serial.print(icons::name(i)); Serial.print(i + 1 < icons::count() ? ", " : "\n"); }
    return true;
  }
  if (cmdBaixa == "demo icones") {
    for (int i = 0; i < icons::count(); i++) eye.showIcon(icons::name(i), nullptr, 2200);
    return true;
  }
  if (cmdBaixa.startsWith("icone ")) {
    String resto = cmdBaixa.substring(6); resto.trim();
    int sp = resto.indexOf(' ');
    String nome = sp < 0 ? resto : resto.substring(0, sp);
    String texto = sp < 0 ? "" : resto.substring(sp + 1);
    if (icons::find(nome.c_str()) < 0) Serial.println(F("Icone desconhecido. Digite 'icones' para ver a lista."));
    else mostrarIcone(nome.c_str(), texto);
    return true;
  }
  if (cmdBaixa == "piscar") { eye.blinkNow(); return true; }
  if (cmdBaixa == "falar") { falarAleatoria(); return true; }
  if (cmdBaixa.startsWith("falar ")) { responder(cmdBaixa.substring(6)); return true; }
  if (cmdBaixa.startsWith("expressao ")) {
    String e = cmdBaixa.substring(10);
    if (e == "brava") emotions.setEmotion(Emotion::BRAVA);
    else if (e == "feliz") emotions.setEmotion(Emotion::FELIZ);
    else if (e == "sono") emotions.setEmotion(Emotion::SONOLENTA);
    else if (e == "surpresa") emotions.setEmotion(Emotion::SURPRESA);
    else if (e == "curiosa") emotions.setEmotion(Emotion::CURIOSA);
    else if (e == "entediada") emotions.setEmotion(Emotion::ENTEDIADA);
    else emotions.setEmotion(Emotion::NEUTRA);
    eye.setExpression(emotions.eyeExpression());
    return true;
  }
  return false;
}

// ---------- ponte com o PC ----------
static void emocaoDeTexto(const String& e) {
  if (e == "FELIZ") emotions.setEmotion(Emotion::FELIZ);
  else if (e == "BRAVA") emotions.setEmotion(Emotion::BRAVA);
  else if (e == "ENTEDIADA") emotions.setEmotion(Emotion::ENTEDIADA);
  else if (e == "CURIOSA") emotions.setEmotion(Emotion::CURIOSA);
  else if (e == "SONOLENTA") emotions.setEmotion(Emotion::SONOLENTA);
  else if (e == "SURPRESA") emotions.setEmotion(Emotion::SURPRESA);
  else if (e == "CARINHOSA") emotions.setEmotion(Emotion::CARINHOSA);
}

static void tratarPonte(const PonteEvento& ev) {
  switch (ev.tipo) {
    case PonteEventoTipo::CONECTADA:
      Serial.println(String("Ponte conectada: ") + ev.texto + " acoes. Digite 'ponte acoes'.");
      if (!silencio() && !eye.isSpeaking()) mostrarIcone("wifi", "PONTE OK");
      break;
    case PonteEventoTipo::DESCONECTADA:
      Serial.println(F("Ponte desconectada. Tentando de novo a cada 5 s."));
      break;
    case PonteEventoTipo::ACEITA:
      mostrarIcone("engrenagem", "TAREFA");
      break;
    case PonteEventoTipo::PROGRESSO:
      if (!eye.iconActive()) { String f = ev.texto; f.toUpperCase(); mostrarIcone(ev.icone.c_str(), f); }
      break;
    case PonteEventoTipo::CONFIRMAR:
      emotions.trigger(EmotionTrigger::NOVIDADE);
      mostrarIcone("alerta", "SEGURE BOOT");
      Serial.println(String("[ponte] ") + ev.acao + (ev.repo.length() ? String(" em " + ev.repo) : String("")) + ": " + ev.texto);
      falar(ev.texto);
      falar(GLADOS_DIZ(G_PONTE_CONFIRMAR));
      break;
    case PonteEventoTipo::FIM:
      emotions.trigger(ev.sucesso ? EmotionTrigger::SUCESSO : EmotionTrigger::FALHA);
      emocaoDeTexto(ev.emocao);
      if (!mostrarIcone(ev.icone.c_str())) mostrarIcone(ev.sucesso ? "ok" : "erro");
      if (ev.texto.length()) falar(ev.texto);
      else falar(ev.sucesso ? GLADOS_DIZ(G_SUCESSO) : GLADOS_DIZ(G_FALHA));
      break;
    case PonteEventoTipo::ERRO:
      emotions.trigger(EmotionTrigger::FALHA);
      mostrarIcone("erro");
      falar(ev.texto.length() ? ev.texto : String(GLADOS_DIZ(G_PONTE_SEM_PONTE)));
      break;
  }
  eye.setExpression(emotions.eyeExpression());
}

// ---------- setup / loop ----------
void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(500);
  randomSeed(analogRead(0));
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  ledRgb(0, 0, 0);

  memory.begin();
  if (!eye.begin()) {
    Serial.println(F("OLED nao encontrado. Confira SDA/SCL e o endereco 0x3C/0x3D em config.h."));
  }
  gimbal.begin();
  if (!sensorGesto.begin()) {
    Serial.println(F("Sensor de gestos PAJ7620 nao respondeu (SDA 41 / SCL 42). Sigo sem gestos."));
  }
  emotions.trigger(EmotionTrigger::ACORDAR);

  // Wi-Fi opcional: sem SSID, pula — a assistente continua offline.
  if (strlen(WIFI_SSID) > 0) {
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    unsigned long inicio = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - inicio < 10000) delay(200);
    if (WiFi.status() == WL_CONNECTED) {
      configTime(0, 0, "pool.ntp.org", "time.nist.gov");
      setenv("TZ", "BRT3", 1);
      tzset();
      Serial.println("Wi-Fi conectado. LLM disponível se a chave estiver configurada.");
    } else {
      Serial.println("Wi-Fi não conectou. Continuando offline — sem drama.");
    }
  } else {
    Serial.println("Sem Wi-Fi configurado. Modo offline.");
  }

  notifier.begin();
  ponte.begin();
  proximoAmbiente = millis() + 120000;
  ultimoMarco = memory.interactionCount() / 25;
  afinidadeAvisada = memory.affinity() > 20;
  eye.setPetMode(modo == MODO_PET);
  mostrarAjuda();
  falar(gladosSaudacao());
}

void loop() {
  unsigned long agora = millis();

  if (Serial.available()) {
    String linha = Serial.readStringUntil('\n');
    linha.trim();
    if (linha.length() > 0) {
      String baixa = linha;
      baixa.toLowerCase();
      // Wake word no Serial: "ei glados, ..." — acorda e responde o resto.
      if (isWakeWord(baixa)) {
        acordada = true;
        falar(GLADOS_DIZ(G_ACORDAR));
      } else if (baixa == "ponte" || baixa.startsWith("ponte ")) {
        String r;
        if (!ponte.comandoSerial(linha, r)) falar(GLADOS_DIZ(G_PONTE_SO_BOTAO));  // "ponte sim"
        else if (r.length()) Serial.println(r);
      } else if (!processarControle(baixa)) {
        responder(linha);
      }
      eye.setExpression(emotions.eyeExpression());
    }
  }

  // Botão BOOT: toque curto = tapinha; segurar 2 s = troca de modo
  if (digitalRead(BUTTON_PIN) == LOW) {
    if (!botaoSegurando) { botaoSegurando = true; botaoInicio = agora; botaoLongoFeito = false; }
    else if (!botaoLongoFeito && agora - botaoInicio > BUTTON_HOLD_MS) {
      botaoLongoFeito = true;
      if (ponte.aguardandoConfirmacao()) {
        // Única forma de aprovar uma tarefa que altera arquivos no PC.
        ponte.aprovar();
        mostrarIcone("ok", "APROVADO");
        falar(GLADOS_DIZ(G_PONTE_APROVADO));
      } else {
        trocarModo();
      }
      delay(500);
    }
  } else {
    // Com um plano esperando o botão, toque curto não vira tapinha (evita confusão).
    if (botaoSegurando && !botaoLongoFeito && !ponte.aguardandoConfirmacao() &&
        feat::classificarToque(agora - botaoInicio) == feat::TOQUE_TAPINHA) tapinha();
    botaoSegurando = false;
  }

  // Gesto (PAJ7620): aceno troca de modo. Nunca aprova tarefa da ponte.
  switch (sensorGesto.tick(agora)) {
    case gesto::Acao::TROCAR_MODO: trocarModo(); break;
    case gesto::Acao::CONCORDAR: gimbal.gesture(GimbalGesture::CONCORDAR); break;
    case gesto::Acao::CURIOSA: gimbal.gesture(GimbalGesture::CURIOSA); break;
    case gesto::Acao::NADA: break;
  }

  // LED RGB: âmbar piscando enquanto um plano da ponte espera o BOOT.
  {
    static bool ledAceso = false;
    bool deveAcender = ponte.aguardandoConfirmacao() && (agora / 500) % 2 == 0;
    if (deveAcender != ledAceso) {
      ledAceso = deveAcender;
      if (ledAceso) ledRgb(RGB_LED_BRILHO, RGB_LED_BRILHO * 6 / 10, 0);
      else ledRgb(0, 0, 0);
    }
  }

  emotions.tick(agora);
  // O humor pode mudar sozinho (tédio, esfriar): o rosto acompanha, suave.
  eye.setExpression(emotions.eyeExpression());
  eye.tick(agora);
  // Emoção move o olhar (e o gimbal segue o olho)
  int bx = 0, by = 0;
  emotions.lookBias(bx, by);
  int lx, ly;
  eye.getLook(lx, ly);
  gimbal.look(lx + bx, ly + by);
  if (agora >= proximoGimbal) { gimbal.tick(); proximoGimbal = agora + 20; }
  offline.tick(agora);
  notifier.tick(agora);
  ponte.tick(agora);
  { PonteEvento ev; while (ponte.take(ev)) tratarPonte(ev); }

  // Ícones pedidos fora de uma conversa: fim de timer, avisos de rede.
  {
    String in, it;
    if (offline.takeIcon(in, it)) mostrarIcone(in.c_str(), it);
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
  // Madrugada: uma vez por noite, ela manda você dormir.
  {
    float h = icons::clockNow();
    bool mad = h >= 0 && feat::ehMadrugada((int)(h / 3600.0f));
    if (mad && !madrugadaFalou && !silencio() && !eye.isSpeaking()) {
      madrugadaFalou = true;
      mostrarIcone("lua", "HORA DE DORMIR");
      falar(GLADOS_DIZ(G_MADRUGADA));
    }
    if (h >= 0 && !mad) madrugadaFalou = false;
  }
  // De vez em quando, sozinha, um ícone no lugar do olho (só se estiver quieta).
  if (AMBIENT_ICON_MIN_MS > 0 && agora >= proximoAmbiente) {
    proximoAmbiente = agora + random(AMBIENT_ICON_MIN_MS, AMBIENT_ICON_MAX_MS);
    if (!silencio() && !eye.iconActive() && !eye.isSpeaking()) iconeAmbiente();
  }

  // Fala espontânea: quando o tédio chega, ela comenta; e de tempos em
  // tempos, enquanto continuar entediada. Só no modo GLaDOS.
  if (modo == MODO_GLADOS && !silencio() && emotions.current() == Emotion::ENTEDIADA) {
    if (emocaoAnterior != Emotion::ENTEDIADA) {
      proximoIdle = agora + 2000;
    }
    if (agora >= proximoIdle) {
      falar(GLADOS_DIZ(G_IDLE));
      eye.setExpression(emotions.eyeExpression());
      proximoIdle = agora + random(90000, 180000);
    }
  }
  if (emotions.current() != emocaoAnterior) gestoPorEmocao(emotions.current());
  emocaoAnterior = emotions.current();

  (void)acordada;
  delay(2);  // o olho se limita a ~30 quadros/s sozinho; o gimbal, a 50 Hz
}
