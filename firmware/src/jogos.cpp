// jogos.cpp — ver jogos.h.
#include "jogos.h"
#include <ArduinoJson.h>
#include <Preferences.h>
#include <initializer_list>
#include "app.h"
#include "audio.h"
#include "despertador.h"
#include "jogos_tela.h"
#include "painel.h"
#include "voz_cliente.h"

using namespace jogos;
static Mesa mesa([](long n) -> long { return random(n); });
static Tela telaJogo(display);
static bool sujo = false, novo = false, naTela = false, esperaSoltar = false;

void jogosBegin() {
  Preferences p;
  p.begin("jogos", true);
  mesa.recorde = p.getInt("memoria", 0);
  p.end();
}

bool jogosAtivo() { return mesa.ativo(); }
const char* jogosNome() { return nomeDe(mesa.qual); }
bool jogosPong() { return mesa.qual == PONG; }
bool jogosNaTela() { return mesa.ativo() && !ponte.aguardandoConfirmacao() && !despertadorCantando(); }

// ---------- som ----------
// Bipes curtos, na placa. Se ela já está falando, ficam de fora.
static void bipe(std::initializer_list<int> hz, int ms) {
  if (!audioSpkOk() || audioTocando() || vozEstado() != VozEstado::PARADA) return;
  static int16_t b[320];
  for (int f : hz) {
    const int n = ms * 16;
    float fase = 0;
    for (int i = 0; i < n; i += 320) {
      for (int k = 0; k < 320; k++) {
        const int j = i + k;
        const float borda = j < 80 ? j / 80.0f : j > n - 160 ? (n - j) / 160.0f : 1.0f;  // sem estalo
        fase += 6.2831853f * f / 16000.0f;
        b[k] = j < n ? (int16_t)(5200.0f * borda * sinf(fase)) : 0;
      }
      if (!audioTocar(b, 320)) { audioFimDaFala(); return; }
    }
  }
  audioFimDaFala();
}

static void reagir(Ev e) {
  static const char* const nomes[] = {"", "abriu", "fechou", "", "jogou", "certo", "errado", "maior", "menor", "invalida", "ponto", "pontodela",
                                      "ganhou", "perdeu", "empate", "", "", ""};
  switch (e) {
    case CLIQUE: bipe({900}, 20); break;
    case ELA_JOGOU: bipe({440}, 50); break;
    case CERTO: bipe({880, 1175}, 60); break;
    case ERRADO: case INVALIDA: bipe({220}, 140); break;
    case MAIOR: bipe({520, 780}, 70); break;
    case MENOR: bipe({780, 520}, 70); break;
    case PONTO: bipe({988}, 90); break;
    case PONTO_DELA: bipe({330}, 90); break;
    case TOM_CIMA: bipe({784}, 160); break;
    case TOM_OK: bipe({587}, 160); break;
    case TOM_BAIXO: bipe({392}, 160); break;
    case GANHOU:
      bipe({523, 659, 784, 1047}, 90);
      emotions.setEmotion(mesa.qual == MEMORIA ? Emotion::SURPRESA : Emotion::BRAVA);
      memory.recordInteraction(true);
      break;
    case PERDEU:
      bipe({392, 330, 262}, 130);
      emotions.setEmotion(Emotion::CONVENCIDA);
      memory.recordInteraction(true);
      break;
    case EMPATE: bipe({440, 440}, 90); emotions.setEmotion(Emotion::ENTEDIADA); break;
    default: break;
  }
  if (mesa.qual == MEMORIA && e == GANHOU) {
    Preferences p;
    p.begin("jogos", false);
    p.putInt("memoria", mesa.recorde);
    p.end();
  }
  if (*nomes[e]) painelJogo(jogosNome(), nomes[e]);
}

// ---------- o app acompanha ----------
static String contado;
void jogosContar() { contado = ""; }
/** Só o que a pessoa pode saber: número e palavra saem inteiros no fim. No pong, quem mostra a bola é o espelho da tela. */
static void contar(unsigned long agora) {
  static unsigned long em = 0;
  if (agora - em < 50 || !painelOuvido()) return;
  em = agora;
  JsonDocument d;
  d["jogo"] = jogosNome();
  if (mesa.ativo() && mesa.qual != MENU) {
    d["fim"] = mesa.fim;
    d["r"] = mesa.resultado;
    d["p"][0] = mesa.placar[0];
    d["p"][1] = mesa.placar[1];
    switch (mesa.qual) {
      case VELHA: {
        char c[10] = {};
        for (int i = 0; i < 9; i++) c[i] = '0' + mesa.casa[i];
        d["casas"] = c;
        d["vez"] = !mesa.vezDela;
        d["linha"] = mesa.linha;
        break;
      }
      case PPT:
        d["fase"] = (int)mesa.fase;
        d["mao"] = mesa.mao;
        if (mesa.fase == Mesa::REVELA || mesa.fim) { d["dela"] = mesa.dela; d["rodada"] = mesa.rodada; }
        break;
      case MEMORIA:
        d["n"] = mesa.nseq;
        d["feitas"] = mesa.mostrando ? 0 : mesa.onde;
        d["olhe"] = mesa.mostrando;
        d["aceso"] = mesa.aceso;
        d["recorde"] = mesa.recorde;
        break;
      case NUMERO:
        d["min"] = mesa.min;
        d["max"] = mesa.max;
        d["n"] = mesa.numero;
        d["faltam"] = Mesa::TENTATIVAS - mesa.tentativas;
        if (mesa.fim) d["era"] = mesa.segredo;
        break;
      case FORCA: {
        const Palavra& p = kPalavras[mesa.palavra];
        String m, u;
        for (const char* c = p.p; *c; c++) m += mesa.revelada(*c) || mesa.fim ? *c : '_';
        for (int i = 0; i < 26; i++) if (mesa.usadas >> i & 1) u += (char)('A' + i);
        d["palavra"] = m;
        d["usadas"] = u;
        d["dica"] = p.dica;
        d["erros"] = mesa.erros;
        break;
      }
      case PONG: d["parada"] = mesa.parada; break;
      default: break;
    }
  }
  String s;
  serializeJson(d, s);
  if (s == contado) return;
  contado = s;
  painelMesa(s);
}

// Dedo no botão do app: vale um instante e é renovado. Se o celular sumir, a raquete para.
static int8_t dedo = 0;
static unsigned long dedoAte = 0;

void jogosTick(unsigned long agora) {
  if (jogosNaTela()) mesa.tick(agora);  // com um plano na tela, a partida espera
  for (Ev e; (e = mesa.tirar()) != NADA;) { sujo = true; reagir(e); }
  const bool ver = jogosNaTela();
  if (ver != naTela) {
    naTela = ver;
    sujo = novo = true;
    eye.emprestar(ver);
    if (!ver) mesa.segurando(false, false);
  }
  contar(agora);
  if (!ver) return;
  emotions.despertar();
  static unsigned long quadro = 0;
  // O pong precisa de fluidez; o resto muda pouco, e o I2C é dividido com o som.
  if (!sujo && agora - quadro < (mesa.qual == PONG ? 33u : 80u)) return;
  quadro = agora;
  sujo = false;
  static uint8_t antes[OLED_WIDTH * OLED_HEIGHT / 8];
  telaJogo.desenhar(mesa, agora);
  const uint8_t* fb = display.getBuffer();
  if (!fb || (!novo && !memcmp(antes, fb, sizeof antes))) return;
  novo = false;
  memcpy(antes, fb, sizeof antes);
  display.display();
}

void jogosAbrirLista() {
  emotions.despertar();
  mesa.abrir(MENU, millis());
  esperaSoltar = true;
}

namespace {
/** Um botão sem repique: aperto na hora, soltura e quanto durou. */
struct Botao {
  bool firme = false, bruto = false;
  unsigned long mudou = 0, desde = 0;
  int ler(bool v, unsigned long agora) {  // 1 apertou, -1 soltou
    if (v != bruto) { bruto = v; mudou = agora; }
    if (bruto == firme || agora - mudou < 25) return 0;
    firme = bruto;
    if (firme) desde = agora;
    return firme ? 1 : -1;
  }
};
}  // namespace

bool jogosBotoes(bool boot, bool cima, bool baixo, unsigned long agora) {
  static Botao b, c, d;
  static bool voltou = false;
  const int eb = b.ler(boot, agora), ec = c.ler(cima, agora), ed = d.ler(baixo, agora);
  if (!jogosNaTela()) {
    // Saiu segurando o BOOT: o mesmo aperto não pode virar troca de modo.
    if (esperaSoltar && !boot && !cima && !baixo && !b.firme && !c.firme && !d.firme) esperaSoltar = false;
    return esperaSoltar;
  }
  if (esperaSoltar) {
    if (boot || cima || baixo) return true;
    esperaSoltar = false;
    return true;
  }
  if (dedo && (long)(agora - dedoAte) > 0) dedo = 0;
  mesa.segurando(c.firme || dedo < 0, d.firme || dedo > 0);
  if (ec > 0) mesa.tecla(CIMA, agora);
  if (ed > 0) mesa.tecla(BAIXO, agora);
  if (eb > 0) voltou = false;
  if (b.firme && !voltou && agora - b.desde > 900) {
    voltou = true;
    mesa.voltar(agora);
    esperaSoltar = true;
  }
  if (eb < 0 && !voltou) { mesa.tecla(ENTRA, agora); if (!mesa.ativo()) esperaSoltar = true; }
  if (ec || ed || eb) sujo = true;
  return true;
}

bool jogosComando(const String& c) {
  const unsigned long agora = millis();
  if (c == "sair") { mesa.fechar(); return true; }
  if (c.startsWith("segura ")) {
    dedo = c.endsWith("cima") ? -1 : c.endsWith("baixo") ? 1 : 0;
    dedoAte = agora + 700;
    return true;
  }
  if (c.startsWith("diz ")) {
    // Uma ou várias: "diz cima cima baixo".
    String r = c.substring(4);
    r.trim();
    bool ok = false;
    while (r.length()) {
      const int s = r.indexOf(' ');
      const String p = s < 0 ? r : r.substring(0, s);
      if (!mesa.dizer(p.c_str(), agora)) break;
      ok = true;
      r = s < 0 ? String("") : r.substring(s + 1);
    }
    return ok;
  }
  const Qual q = c == "abrir" ? MENU : porNome(c.c_str());
  if (q == NENHUM) return false;
  emotions.despertar();
  mesa.abrir(q, agora);
  return true;
}
