#pragma once
// jogos_logic.h — os jogos que rodam dentro do robô, sem Wi-Fi e sem PC. Sem Arduino:
// roda no teste de PC (tests/host/jogos_test.cpp). A tela está em jogos_tela.h.
//
// Três teclas (CIMA, BAIXO, ENTRA) jogam tudo. Quem fala joga pelo mesmo caminho: dizer("5").
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace jogos {

enum Qual : uint8_t { NENHUM, MENU, VELHA, PPT, MEMORIA, NUMERO, FORCA, PONG, NQUAL };
enum Tecla : uint8_t { CIMA, BAIXO, ENTRA };
// GANHOU, PERDEU e EMPATE são do ponto de vista da pessoa.
enum Ev : uint8_t { NADA, ABRIU, FECHOU, CLIQUE, ELA_JOGOU, CERTO, ERRADO, MAIOR, MENOR, INVALIDA, PONTO, PONTO_DELA, GANHOU, PERDEU, EMPATE,
                    TOM_CIMA, TOM_BAIXO, TOM_OK };

inline const char* nomeDe(Qual q) {
  static const char* const n[] = {"", "menu", "velha", "ppt", "memoria", "numero", "forca", "pong"};
  return n[q < NQUAL ? q : 0];
}
inline Qual porNome(const char* s) {
  for (int i = 1; i < NQUAL; i++) if (!strcmp(s, nomeDe((Qual)i))) return (Qual)i;
  return NENHUM;
}

struct Palavra { const char* p; const char* dica; };
// Até 11 letras, sem acento: é o que cabe na tela.
static const Palavra kPalavras[] = {
    {"CACHORRO", "BICHO"}, {"ELEFANTE", "BICHO"}, {"GIRAFA", "BICHO"}, {"JACARE", "BICHO"}, {"TARTARUGA", "BICHO"}, {"FORMIGA", "BICHO"},
    {"BORBOLETA", "BICHO"}, {"PINGUIM", "BICHO"}, {"GOLFINHO", "BICHO"}, {"CORUJA", "BICHO"},
    {"BANANA", "COMIDA"}, {"MORANGO", "COMIDA"}, {"ABACAXI", "COMIDA"}, {"CHOCOLATE", "COMIDA"}, {"LASANHA", "COMIDA"}, {"PIPOCA", "COMIDA"},
    {"FEIJOADA", "COMIDA"}, {"PASTEL", "COMIDA"}, {"QUEIJO", "COMIDA"}, {"BOLO", "COMIDA"},
    {"BRASIL", "LUGAR"}, {"JAPAO", "LUGAR"}, {"PRAIA", "LUGAR"}, {"ESCOLA", "LUGAR"}, {"HOSPITAL", "LUGAR"}, {"MERCADO", "LUGAR"},
    {"FLORESTA", "LUGAR"}, {"CINEMA", "LUGAR"}, {"PORTUGAL", "LUGAR"}, {"MUSEU", "LUGAR"},
    {"PORTAL", "CIENCIA"}, {"ROBO", "CIENCIA"}, {"PLANETA", "CIENCIA"}, {"FOGUETE", "CIENCIA"}, {"LASER", "CIENCIA"}, {"TURRET", "CIENCIA"},
    {"GRAVIDADE", "CIENCIA"}, {"ATOMO", "CIENCIA"}, {"NEUROTOXINA", "CIENCIA"}, {"CUBO", "CIENCIA"},
    {"CADEIRA", "OBJETO"}, {"JANELA", "OBJETO"}, {"RELOGIO", "OBJETO"}, {"MOCHILA", "OBJETO"}, {"GARRAFA", "OBJETO"}, {"TESOURA", "OBJETO"},
    {"VIOLAO", "OBJETO"}, {"TECLADO", "OBJETO"}, {"ESPELHO", "OBJETO"}, {"LAMPADA", "OBJETO"}};
static const int kNPalavras = sizeof kPalavras / sizeof *kPalavras;

inline int vencedor(const char* c, int* linha = nullptr) {  // 0 ninguém, 1 pessoa, 2 ela, 3 velha
  static const uint8_t L[8][3] = {{0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {0, 3, 6}, {1, 4, 7}, {2, 5, 8}, {0, 4, 8}, {2, 4, 6}};
  for (int i = 0; i < 8; i++)
    if (c[L[i][0]] && c[L[i][0]] == c[L[i][1]] && c[L[i][0]] == c[L[i][2]]) { if (linha) *linha = i; return c[L[i][0]]; }
  for (int i = 0; i < 9; i++) if (!c[i]) return 0;
  return 3;
}

class Mesa {
 public:
  explicit Mesa(long (*sorte)(long)) : sorte_(sorte) {}

  Qual qual = NENHUM;
  bool fim = false;        // acabou: OK joga outra
  int resultado = 0;       // 1 pessoa, -1 ela, 0 empate
  int placar[2] = {0, 0};  // pessoa, ela
  int menu = 0;            // item escolhido, 0..6 (6 = sair)
  // velha
  char casa[9]; int cursor = 0; bool vezDela = false, elaComeca = false; int linha = -1;
  // pedra (0), papel (1), tesoura (2)
  int mao = 0, dela = 0; enum { ESCOLHE, CONTA, REVELA } fase = ESCOLHE; int rodada = 0;
  // memória
  uint8_t seq[64]; int nseq = 0, onde = 0; bool mostrando = false; int aceso = -1; int recorde = 0;
  // número
  int numero = 50, segredo = 0, min = 1, max = 100, tentativas = 0; static constexpr int TENTATIVAS = 8;
  // forca
  int palavra = 0; uint32_t usadas = 0; int erros = 0, letra = 0; static constexpr int ERROS = 6;
  // pong (px; a bola é um quadrado de 3)
  float bx = 64, by = 32, vx = 0, vy = 0, eu = 24, ela = 24; bool parada = true; static constexpr int RAQ = 14, META = 5;

  bool ativo() const { return qual != NENHUM; }

  void abrir(Qual q, unsigned long agora) {
    if (q == NENHUM) { fechar(); return; }
    if (q != qual) { placar[0] = placar[1] = 0; elaComeca = false; }
    if (q >= VELHA) menu = q - VELHA;
    qual = q;
    toque_ = agora;
    ev(ABRIU);
    nova(agora);
  }
  void fechar() { if (qual != NENHUM) { qual = NENHUM; ev(FECHOU); } }
  /** Segurou o ENTRA: do jogo para a lista, da lista para fora. */
  void voltar(unsigned long agora) { if (qual == MENU) fechar(); else abrir(MENU, agora); }

  /** O próximo aviso (som, fala, reação), ou NADA. */
  Ev tirar() {
    if (!nev_) return NADA;
    const Ev e = evs_[0];
    for (int i = 1; i < nev_; i++) evs_[i - 1] = evs_[i];
    nev_--;
    return e;
  }

  void tecla(Tecla t, unsigned long agora) {
    toque_ = agora;
    if (fim) { if (t == ENTRA && agora - fimEm_ > 600) nova(agora); return; }
    const int d = t == CIMA ? -1 : 1;
    switch (qual) {
      case MENU:
        if (t != ENTRA) { menu = (menu + 7 + d) % 7; ev(CLIQUE); }
        else if (menu == 6) fechar();
        else abrir((Qual)(VELHA + menu), agora);
        break;
      case VELHA:
        if (vezDela) return;
        if (t == ENTRA) { jogarVelha(cursor, agora); return; }
        for (int i = 0; i < 9; i++) { cursor = (cursor + 9 + d) % 9; if (!casa[cursor]) break; }
        ev(CLIQUE);
        break;
      case PPT:
        if (fase != ESCOLHE) return;
        if (t == ENTRA) escolherMao(mao, agora); else { mao = (mao + 3 + d) % 3; ev(CLIQUE); }
        break;
      case MEMORIA: if (!mostrando) repetir(t, agora); break;
      case NUMERO:
        if (t == ENTRA) chutar(numero, agora); else { numero = limita(numero - d, 1, 100); ev(CLIQUE); }
        break;
      case FORCA:
        if (t == ENTRA) chutarLetra(letra, agora); else { andarLetra(d); ev(CLIQUE); }
        break;
      case PONG: if (t == ENTRA && parada) sacar(); break;
      default: break;
    }
  }
  /** Dedo parado em cima ou embaixo: no número acelera, no pong é a raquete. */
  void segurando(bool cima, bool baixo) { cima_ = cima; baixo_ = baixo; }

  /** Jogada falada ou vinda do app, já limpa: "5", "pedra", "a", "banana", "cima". false = não serve aqui. */
  bool dizer(const char* s, unsigned long agora) {
    toque_ = agora;
    const int n = atoi(s);
    if (!strcmp(s, "ok")) { tecla(ENTRA, agora); return true; }
    if (fim || !ativo()) return false;
    if (qual == VELHA && n >= 1 && n <= 9) { if (vezDela) return false; if (casa[n - 1]) { ev(INVALIDA); return true; } jogarVelha(cursor = n - 1, agora); return true; }
    if (qual == PPT && fase == ESCOLHE) for (int i = 0; i < 3; i++) if (!strcmp(s, kMao[i])) { mao = i; escolherMao(i, agora); return true; }
    if (qual == NUMERO && n >= 1 && n <= 100) { numero = n; chutar(n, agora); return true; }
    if (qual == MEMORIA && !mostrando) for (int i = 0; i < 3; i++) if (!strcmp(s, kTecla[i])) { repetir((Tecla)i, agora); return true; }
    if (qual == FORCA) {
      const int k = (int)strlen(s);
      for (int i = 0; i < k; i++) if (s[i] < 'a' || s[i] > 'z') return false;
      if (k == 1) { letra = s[0] - 'a'; if (usadas >> letra & 1) ev(INVALIDA); else chutarLetra(letra, agora); return true; }
      if (k > 2) { chutarPalavra(s, agora); return true; }
    }
    return false;
  }

  void tick(unsigned long agora) {
    const unsigned long dt = agora - antes_;
    antes_ = agora;
    if (!ativo()) return;
    if (agora - toque_ > PARADO_MS && (long)(agora - toque_) > 0) { fechar(); return; }
    if (fim) return;
    if (qual == VELHA && vezDela && venceu(agora)) jogarEla(agora);
    if (qual == PPT && fase == CONTA && venceu(agora)) revelar(agora);
    else if (qual == PPT && fase == REVELA && venceu(agora)) { fase = ESCOLHE; if (placar[0] == 3 || placar[1] == 3) acabar(placar[0] == 3 ? 1 : -1, agora, false); }
    if (qual == MEMORIA) tickMemoria(agora);
    if (qual == NUMERO) tickNumero(agora);
    if (qual == PONG) tickPong(agora, dt > 60 ? 60 : dt);
  }

  bool revelada(char c) const { return usadas >> (c - 'A') & 1; }
  int fracao(unsigned long agora) const { const long f = (long)(quando_ - agora); return f > 0 ? (int)f : 0; }  // ms até o próximo passo

  static constexpr unsigned long PARADO_MS = 120000;  // esqueceram dela: volta o rosto

 private:
  long (*sorte_)(long);
  Ev evs_[8]; int nev_ = 0;
  unsigned long toque_ = 0, antes_ = 0, quando_ = 0, fimEm_ = 0, rep_ = 0;
  bool cima_ = false, baixo_ = false;
  float mira_ = 0;
  static constexpr const char* kMao[3] = {"pedra", "papel", "tesoura"};
  static constexpr const char* kTecla[3] = {"cima", "baixo", "meio"};

  static int limita(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
  static float limitaf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
  void ev(Ev e) { if (nev_ < 8) evs_[nev_++] = e; }
  bool venceu(unsigned long agora) const { return (long)(agora - quando_) >= 0; }
  void acabar(int r, unsigned long agora, bool conta = true) {
    fim = true; resultado = r; fimEm_ = agora;
    if (conta && r) placar[r > 0 ? 0 : 1]++;
    ev(r > 0 ? GANHOU : r < 0 ? PERDEU : EMPATE);
  }

  void nova(unsigned long agora) {
    fim = false; toque_ = agora; antes_ = agora;
    switch (qual) {
      case VELHA:
        memset(casa, 0, sizeof casa); cursor = 4; linha = -1;
        vezDela = elaComeca; elaComeca = !elaComeca; quando_ = agora + 900;
        break;
      case PPT: placar[0] = placar[1] = 0; fase = ESCOLHE; rodada = 0; break;
      case MEMORIA: nseq = 0; crescer(agora + 700); break;
      case NUMERO: segredo = 1 + sorte_(100); numero = 50; min = 1; max = 100; tentativas = 0; break;
      case FORCA: { const int p = sorte_(kNPalavras); palavra = p == palavra ? (p + 1) % kNPalavras : p; usadas = 0; erros = 0; letra = 0; break; }
      case PONG: placar[0] = placar[1] = 0; eu = ela = 32 - RAQ / 2.0f; centro(); break;
      default: break;
    }
  }

  // ---------- jogo da velha ----------
  void conferir(unsigned long agora) {
    const int v = vencedor(casa, &linha);
    if (v) acabar(v == 1 ? 1 : v == 2 ? -1 : 0, agora);
  }
  void jogarVelha(int i, unsigned long agora) {
    if (casa[i]) { ev(INVALIDA); return; }
    casa[i] = 1; ev(CLIQUE);
    vezDela = true; quando_ = agora + 700 + sorte_(500);
    conferir(agora);
  }
  int valor(char* c, int quem) {  // melhor resultado para quem joga: 1, 0, -1
    const int v = vencedor(c);
    if (v) return v == 3 ? 0 : v == quem ? 1 : -1;
    int melhor = -2;
    for (int i = 0; i < 9 && melhor < 1; i++) if (!c[i]) { c[i] = quem; const int x = -valor(c, 3 - quem); c[i] = 0; if (x > melhor) melhor = x; }
    return melhor;
  }
  // Perfeita ela nunca perderia, e isso cansa: uma jogada em cada cinco é no palpite, menos para fechar a própria linha.
  void jogarEla(unsigned long agora) {
    int melhor = -2, vagas[9], n = 0;
    const bool palpite = sorte_(5) == 0;
    for (int i = 0; i < 9; i++) if (!casa[i]) {
      casa[i] = 2;
      const int v = vencedor(casa) == 2 ? 3 : palpite ? 0 : -valor(casa, 1);
      casa[i] = 0;
      if (v > melhor) { melhor = v; n = 0; }
      if (v == melhor) vagas[n++] = i;
    }
    if (!n) return;
    casa[vagas[sorte_(n)]] = 2;
    vezDela = false; ev(ELA_JOGOU);
    if (casa[cursor]) for (int i = 0; i < 9; i++) if (!casa[i]) { cursor = i; break; }
    conferir(agora);
  }

  // ---------- pedra, papel e tesoura: quem fizer 3 ----------
  void escolherMao(int m, unsigned long agora) { mao = m; dela = sorte_(3); fase = CONTA; quando_ = agora + 1200; ev(CLIQUE); }
  void revelar(unsigned long agora) {
    fase = REVELA; quando_ = agora + 2000;
    rodada = mao == dela ? 0 : (mao - dela + 3) % 3 == 1 ? 1 : -1;
    if (rodada) placar[rodada > 0 ? 0 : 1]++;
    ev(rodada > 0 ? PONTO : rodada < 0 ? PONTO_DELA : ELA_JOGOU);
  }

  // ---------- memória: repetir a sequência ----------
  void crescer(unsigned long em) { if (nseq < 64) seq[nseq++] = sorte_(3); onde = 0; mostrando = true; aceso = -1; quando_ = em; }
  void tickMemoria(unsigned long agora) {
    if (!venceu(agora)) return;
    if (!mostrando) { aceso = -1; return; }
    const int ligado = nseq > 10 ? 260 : 520 - nseq * 24;
    if (aceso >= 0) { aceso = -1; quando_ = agora + ligado / 2; onde++; }
    else if (onde < nseq) { aceso = seq[onde]; ev((Ev)(TOM_CIMA + aceso)); quando_ = agora + ligado; }
    else { mostrando = false; onde = 0; }
    toque_ = mostrando ? agora : toque_;
  }
  void repetir(Tecla t, unsigned long agora) {
    aceso = t; quando_ = agora + 220;
    if (seq[onde] != t) {
      const int pontos = nseq - 1;
      const bool bateu = pontos > recorde;
      if (bateu) recorde = pontos;
      placar[0] = pontos;
      acabar(bateu ? 1 : -1, agora, false);
      return;
    }
    ev((Ev)(TOM_CIMA + t));
    if (++onde == nseq) { placar[0] = nseq; ev(CERTO); crescer(agora + 900); }
  }

  // ---------- adivinhar o número ----------
  void chutar(int n, unsigned long agora) {
    tentativas++;
    if (n == segredo) { acabar(1, agora); return; }
    if (n < segredo) { if (n >= min) min = n + 1; } else if (n <= max) max = n - 1;
    if (tentativas == TENTATIVAS) { acabar(-1, agora); return; }
    ev(n < segredo ? MAIOR : MENOR);
  }
  void tickNumero(unsigned long agora) {
    if (cima_ == baixo_) { rep_ = agora + 450; return; }
    if ((long)(agora - rep_) < 0) return;
    rep_ = agora + 70; toque_ = agora;
    numero = limita(numero + (cima_ ? 1 : -1), 1, 100);
  }

  // ---------- forca ----------
  void andarLetra(int d) { for (int i = 0; i < 26; i++) { letra = (letra + 26 + d) % 26; if (!(usadas >> letra & 1)) return; } }
  void chutarLetra(int l, unsigned long agora) {
    if (usadas >> l & 1) { ev(INVALIDA); return; }
    usadas |= 1u << l;
    const char* p = kPalavras[palavra].p;
    const bool tem = strchr(p, 'A' + l) != nullptr;
    if (!tem) erros++;
    bool falta = false;
    for (const char* c = p; *c; c++) if (!revelada(*c)) falta = true;
    if (!falta) acabar(1, agora); else if (erros >= ERROS) acabar(-1, agora); else ev(tem ? CERTO : ERRADO);
    if (!fim) andarLetra(1);
  }
  void chutarPalavra(const char* s, unsigned long agora) {
    const char* p = kPalavras[palavra].p;
    size_t i = 0;
    while (p[i] && s[i] == p[i] + 32) i++;
    if (!p[i] && !s[i]) { for (const char* c = p; *c; c++) usadas |= 1u << (*c - 'A'); acabar(1, agora); return; }
    if (++erros >= ERROS) acabar(-1, agora); else ev(ERRADO);
  }

  // ---------- pong: quem fizer 5 ----------
  void centro() { bx = 63; by = 30; vx = vy = 0; parada = true; mira_ = 0; }
  void sacar() { parada = false; vx = (placar[0] + placar[1]) % 2 ? 46 : -46; vy = (sorte_(2) ? 1 : -1) * (14 + sorte_(18)); ev(CLIQUE); }
  void rebater(float raq, float lado) {
    const float f = limitaf((by + 1.5f - raq - RAQ / 2.0f) / (RAQ / 2.0f), -1, 1);
    const float v = limitaf((vx < 0 ? -vx : vx) * 1.06f, 40, 105);
    vx = lado * v; vy = f * 52 + (sorte_(9) - 4);
    // O erro de mira dela muda a cada rebatida, e cresce com a velocidade: dá para ganhar.
    mira_ = (sorte_(201) - 100) / 100.0f * (5 + v / 8);
    ev(CLIQUE);
  }
  void tickPong(unsigned long agora, unsigned long dt) {
    const float s = dt / 1000.0f;
    if (cima_ != baixo_) { eu = limitaf(eu + (cima_ ? -78 : 78) * s, 0, 64 - RAQ); toque_ = agora; }
    if (parada) return;
    const float alvo = (vx > 0 && bx > 40 ? by + 1.5f + mira_ : 32) - RAQ / 2.0f, passo = 30 * s;
    ela = limitaf(ela + limitaf(alvo - ela, -passo, passo), 0, 64 - RAQ);
    bx += vx * s; by += vy * s;
    if (by < 0) { by = -by; vy = -vy; }
    if (by > 61) { by = 122 - by; vy = -vy; }
    if (vx < 0 && bx <= 5 && bx > 0 && by + 3 >= eu && by <= eu + RAQ) { bx = 5; rebater(eu, 1); }
    if (vx > 0 && bx >= 120 && bx < 125 && by + 3 >= ela && by <= ela + RAQ) { bx = 120; rebater(ela, -1); }
    if (bx < -4 || bx > 129) {
      const bool minha = bx > 0;
      placar[minha ? 0 : 1]++;
      toque_ = agora;
      centro();
      if (placar[0] == META || placar[1] == META) acabar(minha ? 1 : -1, agora, false); else ev(minha ? PONTO : PONTO_DELA);
    }
  }
};

}  // namespace jogos
