// comandos.cpp — o que ela faz com uma linha de texto (Serial hoje, voz depois).
// Fluxo: wake word -> "ponte ..." -> controle -> responder().
// responder(): NLU local -> intenção offline -> ponte com o PC -> fallback.
#include "app.h"
#include "jogos.h"
#include "gesto.h"
#include "nlu.h"
#include "painel.h"
#include "voice.h"
#include "voz_cliente.h"
#include "weather.h"

static bool acordada = true;  // wake word: "ei glados" acorda; sem ela, escuta igual no Serial
static bool executarNlu(const nlu::Resultado& r);

int brilho() { return brilhoPct; }
void mudarBrilho(int pct) {
  brilhoPct = pct < 5 ? 5 : (pct > 100 ? 100 : pct);  // rotinas.cpp manda para a tela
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

// ---------- responder ----------
void responder(const String& entradaOriginal) {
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
      reagirElogio();
      falar(GLADOS_DIZ(G_AFINIDADE_ALTA));
    } else {
      falar(GLADOS_DIZ(G_AFINIDADE_BAIXA));
    }
    return;
  }
  if (baixa.indexOf("voce e otima") >= 0 || baixa.indexOf("você é ótima") >= 0 ||
      baixa.indexOf("voce e incrivel") >= 0 || baixa.indexOf("te amo") >= 0) {
    reagirElogio();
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

  // 0) NLU local: entende frase livre em português, sem rede e sem PC.
  {
    nlu::Resultado nr;
    if (nlu::entender(entrada.c_str(), OfflineAssistant::contexto(), nr)) {
      if (nr.tipo == nlu::Tipo::ELOGIO) { reagirElogio(); memory.recordInteraction(true); }
      else if (nr.tipo == nlu::Tipo::INSULTO) { emotions.trigger(EmotionTrigger::INSULTO); memory.recordInteraction(false); }
      else { emotions.trigger(EmotionTrigger::INTERACAO); memory.recordInteraction(true); }
      if (nr.tipo == nlu::Tipo::DESPEDIDA) emotions.setEmotion(Emotion::TRISTE);
      else if (nr.tipo == nlu::Tipo::SENHA) emotions.setEmotion(Emotion::DESCONFIADA);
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
      falar(gladosEspera());
      return;
    }
  }

  // 3) Fallback offline: reação de dev (bug, git, deploy...) se houver,
  // senão "não sei" no tom dela.
  emotions.trigger(EmotionTrigger::INTERACAO);
  memory.recordInteraction(true);
  const char* dev = gladosReacaoDev(baixa);
  const char* icDev = iconeDev(baixa);
  if (icDev) mostrarIcone(icDev);
  if (dev) falar(dev);
  else falar(GLADOS_DIZ(G_DESCONHECIDO));
}

// ---------- jogos, clima e funções ----------
static void resultadoJogo(int r, const String& texto) {
  if (r > 0) {
    emotions.trigger(EmotionTrigger::FALHA);
    mostrarIcone("erro", texto);
    falar(GLADOS_DIZ(G_JOGO_GANHOU));
  } else if (r < 0) {  // ela ganhou
    emotions.setEmotion(Emotion::CONVENCIDA);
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

static void dizerClima(const Clima& c) {
  mostrarIcone(feat::iconeClima(c.codigo), String((int)(c.temp + (c.temp >= 0 ? 0.5f : -0.5f))) + " GRAUS");
  falar(gladosFmt(GLADOS_DIZ(G_CLIMA_FMT), String(c.temp, 0) + " graus"));
}

static bool falarClima() {
  Clima c = weatherFetch();
  if (c.ok) { dizerClima(c); return true; }
  if (!weatherBuscando()) return false;  // sem Wi-Fi: assistente offline
  mostrarIcone("wifi", "CLIMA");
  return true;                           // a resposta sai em comandosTick()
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
    if (resto.length() == 0) resto = "abrir";
    if (jogosComando(resto)) return true;
    if (resto.startsWith("diz ")) return true;  // jogada que não serve agora: silêncio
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

// Nome desconhecido vira NEUTRA.
static void expressar(const String& nome) {
  Emotion e = Emotion::NEUTRA;
  EmotionEngine::porNome(nome.c_str(), e);
  emotions.setEmotion(e);
}

// "demo rostos": todos os humores, um a cada 2,5 s, terminando em NEUTRA.
static const unsigned long kDemoMs = 2500;
static int demoRosto = -1;  // próximo da lista; -1 = parada
static unsigned long demoEm = 0;

// "gesto danca": os nomes são os mesmos do app.
struct NomeGesto { const char* nome; GimbalGesture g; };
static const NomeGesto kNomesGesto[] = {
  {"sim", GimbalGesture::CONCORDAR}, {"nao", GimbalGesture::NEGAR}, {"tremer", GimbalGesture::TREMER}, {"cair", GimbalGesture::CAIR},
  {"curiosa", GimbalGesture::CURIOSA}, {"pulo", GimbalGesture::PULO}, {"bocejo", GimbalGesture::BOCEJO}, {"espreguicar", GimbalGesture::ESPREGUICAR},
  {"procurar", GimbalGesture::PROCURAR}, {"duvida", GimbalGesture::DUVIDA}, {"desprezo", GimbalGesture::DESPREZO}, {"suspiro", GimbalGesture::SUSPIRO},
  {"danca", GimbalGesture::DANCAR}, {"susto", GimbalGesture::SUSTO}, {"pensar", GimbalGesture::PENSAR}, {"animada", GimbalGesture::ANIMADA},
  {"balanco", GimbalGesture::BALANCO}, {"rock", GimbalGesture::ROCK}, {"robo", GimbalGesture::ROBO}, {"giro", GimbalGesture::GIRO}, {"twist", GimbalGesture::TWIST}, {"samba", GimbalGesture::SAMBA}, {"onda", GimbalGesture::ONDA}, {"valsa", GimbalGesture::VALSA}};
static_assert(sizeof kNomesGesto / sizeof *kNomesGesto == kGestos, "um nome por gesto");

static void demoTick(unsigned long agora) {
  if (demoRosto < 0 || (long)(agora - demoEm) < 0) return;
  demoEm = agora + kDemoMs;
  const Emotion e = (Emotion)(demoRosto % kEmocoes);  // a volta inteira cai na NEUTRA
  emotions.setEmotion(e);
  Serial.println(String("rosto: ") + emotions.name());
  demoRosto = demoRosto >= kEmocoes ? -1 : demoRosto + 1;
}

// ---------- comandos de controle ----------
void mostrarAjuda() {
  Serial.println(F("--- GLaDOS Assistant ---"));
  Serial.println(F("modo glados | modo pet | emocao | ajuda"));
  Serial.println(F("olhar esquerda|direita|cima|baixo|centro | piscar | falar"));
  Serial.println(F("icones | icone <nome> [texto] | demo icones"));
  Serial.println(F("expressao <humor> | demo rostos | soneca"));
  Serial.println(F("gesto <nome>: sim nao tremer cair curiosa pulo bocejo espreguicar procurar"));
  Serial.println(F("             duvida desprezo suspiro danca susto pensar animada"));
  Serial.println(F("    danca:   balanco rock robo giro twist samba onda valsa"));
  Serial.println(F("  humor: neutra feliz brava entediada curiosa sonolenta surpresa carinhosa"));
  Serial.println(F("         triste desconfiada apaixonada tonta assustada convencida"));
  Serial.println(F("         festeira rindo maravilhada descolada chorosa envergonhada"));
  Serial.println(F("pomodoro 25 5 | pomodoro parar | reuniao 30 | reuniao fim"));
  Serial.println(F("jogo | jogo velha, ppt, memoria, numero, forca, pong | jogo diz 5 | jogo sair | jogo dado | jogo ppt pedra | jogo parimpar par 3 | clima"));
  Serial.println(F("que horas sao | que dia e hoje | timer 5 minutos | lembrete <texto>"));
  Serial.println(F("lembre que <chave> é <valor> | o que voce sabe sobre mim"));
  Serial.println(F("meu nome e <nome> | me conta uma piada | quanto e 12 * 8 | clima"));
  Serial.println(F("ponte | ponte acoes | ponte <acao> [repo] [texto] | ponte nao | ponte ajuda | voz | voz bipe"));
}

const char* nomeModo() { return modo == MODO_PET ? "pet" : modo == MODO_WHEATLEY ? "wheatley" : "glados"; }

void definirModo(Modo novo) {
  emotions.despertar();
  if (novo == modo) {
    falar(novo == MODO_PET ? GLADOS_DIZ(G_JA_PET) : novo == MODO_WHEATLEY ? GLADOS_DIZ(G_JA_WHEATLEY) : GLADOS_DIZ(G_JA_GLADOS));
    return;
  }
  modo = novo;
  gladosTomWheatley() = modo == MODO_WHEATLEY;
  eye.setModo(modo == MODO_PET ? EyeModo::PET : modo == MODO_WHEATLEY ? EyeModo::WHEATLEY : EyeModo::GLADOS);
  eye.setLook(0, 0);
  gimbal.look(0, 0);
  if (modo == MODO_GLADOS) {
    emotions.trigger(EmotionTrigger::ACORDAR);
    falar(GLADOS_DIZ(G_MODO_GLADOS));
  } else if (modo == MODO_WHEATLEY) {
    emotions.trigger(EmotionTrigger::NOVIDADE);
    falar(GLADOS_DIZ(G_MODO_WHEATLEY));
  } else {
    falar(GLADOS_DIZ(G_MODO_PET));
  }
}

// BOOT e aceno: GLaDOS -> pet -> Wheatley -> GLaDOS.
void trocarModo() {
  definirModo(modo == MODO_GLADOS ? MODO_PET : modo == MODO_PET ? MODO_WHEATLEY : MODO_GLADOS);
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
    case Tipo::MODO_PET: definirModo(MODO_PET); return true;
    case Tipo::MODO_WHEATLEY: definirModo(MODO_WHEATLEY); return true;
    case Tipo::MODO_GLADOS: definirModo(MODO_GLADOS); return true;
    case Tipo::OLHAR: {
      static const int8_t dx[] = {-10, 10, 0, 0, 0}, dy[] = {0, 0, -8, 8, 0};
      int i = (r.a >= 0 && r.a <= 4) ? r.a : 4;
      eye.setLook(dx[i], dy[i]);
      gimbal.look(dx[i], dy[i]);
      return true;
    }
    case Tipo::PISCAR: eye.blinkNow(); return true;
    case Tipo::EXPRESSAO: {
      expressar(r.texto);
      eye.setExpression(emotions.eyeExpression());
      return true;
    }
    case Tipo::BRILHO: {
      mudarBrilho(r.a >= 0 ? r.a : brilhoPct + (r.b >= 0 ? 25 : -25));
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
      if (memory.affinity() > 20) { reagirElogio(); falar(GLADOS_DIZ(G_AFINIDADE_ALTA)); }
      else falar(GLADOS_DIZ(G_AFINIDADE_BAIXA));
      return true;
    case Tipo::COMO_ESTA: falar(gladosLinhaPorEmocao(emotions.name())); return true;
    default: return false;
  }
}

bool processarControle(const String& cmdBaixa) {
  demoRosto = -1;  // qualquer comando interrompe a demonstração
  if (processarFuncoes(cmdBaixa)) return true;
  if (cmdBaixa == "ajuda" || cmdBaixa == "help") { mostrarAjuda(); return true; }
  if (cmdBaixa == "modo glados") { definirModo(MODO_GLADOS); return true; }
  if (cmdBaixa == "modo pet") { definirModo(MODO_PET); return true; }
  if (cmdBaixa == "modo wheatley") { definirModo(MODO_WHEATLEY); return true; }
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
  if (cmdBaixa == "demo rostos") { demoRosto = 1; demoEm = millis(); return true; }
  if (cmdBaixa == "soneca") { emotions.dormir(); return true; }
  if (cmdBaixa == "piscar") { eye.blinkNow(); return true; }
  if (cmdBaixa == "falar") { falarAleatoria(); return true; }
  if (cmdBaixa.startsWith("falar ")) { responder(cmdBaixa.substring(6)); return true; }
  int fx, fy;
  if (sscanf(cmdBaixa.c_str(), "sensor %d %d", &fx, &fy) == 2) { gestoFingir(fx, fy); return true; }  // sensor 20 1856 = 20 graus à direita, no meio
  if (cmdBaixa == "sensor") {  // diagnóstico: até onde o sensor de gestos enxerga
    Vulto v;
    if (gestoVulto(v)) {
      int lx, ly;
      eye.getCabeca(lx, ly);
      Serial.printf("sensor x=%d y=%d tamanho=%d brilho=%d seguindo=%d olhar=%d,%d cabeca=%.1f\n", v.x, v.y, v.tamanho, v.brilho, seguidor.seguindo(), lx, ly, gimbal.aDireita());
    }
    else Serial.println(F("sensor nao respondeu"));
    return true;
  }
  if (cmdBaixa.startsWith("gesto ")) {
    const String nome = cmdBaixa.substring(6);
    for (const auto& n : kNomesGesto) if (nome == n.nome) {
      if (n.g == GimbalGesture::BOCEJO) eye.bocejar();
      gimbal.gesture(n.g);
      return true;
    }
    return false;
  }
  if (cmdBaixa.startsWith("expressao ")) {
    String e = cmdBaixa.substring(10); e.trim();
    expressar(e);
    eye.setExpression(emotions.eyeExpression());
    return true;
  }
  return false;
}

// ---------- Serial ----------
void comandosTick() {
  (void)acordada;
  Clima clima;
  if (weatherTake(clima)) {
    if (clima.ok) dizerClima(clima);
    else falar(GLADOS_DIZ(G_CLIMA_ERRO));
  }
  demoTick(millis());
  if (Serial.available()) {
    String linha = Serial.readStringUntil('\n');
    linha.trim();
    if (linha.startsWith("painel ")) {  // app no PC, pelo cabo
      painelReceber(linha.c_str() + 7, PainelVia::USB);
    } else if (linha.length() > 0) {
      emotions.despertar();  // o app consulta a toda hora por "painel": aquilo não é gente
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
      } else if (baixa == "voz" || baixa.startsWith("voz ")) {
        String r;
        Serial.println(vozComandoSerial(baixa, r) ? r : String("use: voz | voz bipe"));
      } else if (!processarControle(baixa)) {
        responder(linha);
      }
      eye.setExpression(emotions.eyeExpression());
    }
  }
}
