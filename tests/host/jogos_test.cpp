// Jogos do robô: regras, ela perde às vezes, nada trava e nada sai da tela.
#include <cstdio>
#include <cstdlib>
#include <string>
#include "jogos_tela.h"
using namespace jogos;
#define OK_(c) do { if (!(c)) { printf("FALHOU linha %d: %s\n", __LINE__, #c); return 1; } } while (0)
static long sorte(long n) { return rand() % n; }
static Adafruit_SSD1306 d;
static void salvar(const char* pasta, const char* nome, const Mesa& m, unsigned long t) {
  Tela(d).desenhar(m, t);
  if (!pasta) return;
  FILE* f = fopen((std::string(pasta) + "/b_" + nome + ".pgm").c_str(), "wb");
  fprintf(f, "P5 128 64 255\n"); for (int i = 0; i < 128 * 64; i++) fputc(d.fb[i] ? 255 : 0, f); fclose(f);
}
static bool saiu(Mesa& m, Ev e) { bool s = false; for (Ev x; (x = m.tirar()) != NADA;) s |= x == e; return s; }

int main(int argc, char** argv) {
  const char* P = argc > 1 ? argv[1] : nullptr;
  srand(7);
  unsigned long t = 1000;
  Mesa m(sorte);

  // Lista: anda, dá a volta, abre, volta e sai.
  m.abrir(MENU, t); salvar(P, "00menu", m, t); m.tecla(CIMA, t); OK_(m.menu == 6); m.tecla(ENTRA, t); OK_(!m.ativo());
  for (int i = 0; i < 6; i++) { m.abrir(MENU, t); m.menu = i; m.tecla(ENTRA, t); OK_(m.qual == VELHA + i); m.voltar(t); OK_(m.qual == MENU && m.menu == i); m.voltar(t); OK_(!m.ativo()); }
  for (int i = 1; i < NQUAL; i++) OK_(porNome(nomeDe((Qual)i)) == i);
  OK_(porNome("xadrez") == NENHUM);

  // Velha contra quem joga ao acaso e contra quem joga bem: sempre termina, e quem joga bem às vezes ganha.
  int r[3] = {0, 0, 0}, bom[3] = {0, 0, 0};
  for (int k = 0; k < 6000; k++) {
    Mesa v(sorte); v.abrir(VELHA, t); if (k % 2) { v.elaComeca = true; v.fim = true; v.tecla(ENTRA, t += 5000); }
    int voltas = 0;
    while (!v.fim) {
      OK_(++voltas < 400);
      t += 100; v.tick(t);
      if (v.vezDela || v.fim) continue;
      int casa = -1;
      if (k >= 3000) {  // bom: ganha, defende, centro, canto
        for (int q = 1; q <= 2 && casa < 0; q++) for (int i = 0; i < 9; i++) if (!v.casa[i]) { v.casa[i] = q; if (vencedor(v.casa) == q) casa = i; v.casa[i] = 0; if (casa >= 0) break; }
        for (int i : {4, 0, 2, 6, 8}) if (casa < 0 && !v.casa[i]) casa = i;
      }
      while (casa < 0 || v.casa[casa]) casa = rand() % 9;
      const char s[2] = {(char)('1' + casa), 0};
      OK_(v.dizer(s, t));
    }
    (k < 3000 ? r : bom)[v.resultado + 1]++;
  }
  printf("velha: ao acaso perde %d empata %d ganha %d | jogando bem perde %d empata %d ganha %d\n", r[0], r[1], r[2], bom[0], bom[1], bom[2]);
  OK_(r[0] > 2000 && bom[2] > 150 && bom[2] < 2000);
  m.abrir(VELHA, t); OK_(m.dizer("5", t)); saiu(m, NADA); m.tick(t += 2000); OK_(!m.vezDela); saiu(m, NADA);
  OK_(m.dizer("5", t) && saiu(m, INVALIDA)); OK_(!m.dizer("pedra", t)); m.tecla(BAIXO, t); OK_(!m.casa[m.cursor]); salvar(P, "01velha", m, t);
  while (!m.fim) { if (!m.vezDela) { m.tecla(ENTRA, t); } m.tick(t += 1500); } salvar(P, "02velhafim", m, t);
  // O toque que terminou a partida não começa outra sem querer.
  { Mesa z(sorte); z.abrir(VELHA, t); while (!z.fim) { if (!z.vezDela) z.tecla(ENTRA, t); z.tick(t += 1500); } z.tecla(ENTRA, t); OK_(z.fim); z.tecla(ENTRA, t += 1000); OK_(!z.fim); }

  // Pedra, papel e tesoura.
  m.abrir(PPT, t); salvar(P, "03ppt", m, t); int g = 0;
  while (!m.fim) { OK_(++g < 200); if (m.fase == Mesa::ESCOLHE) { OK_(m.dizer("papel", t)); if (g == 1) { m.tick(t + 10); salvar(P, "04pptconta", m, t + 300); } } m.tick(t += 1300); if (m.fase == Mesa::REVELA && !m.fim) { salvar(P, "05pptrevela", m, t); OK_(m.rodada == (m.dela == 1 ? 0 : m.dela == 0 ? 1 : -1)); } m.tick(t += 2100); }
  OK_(m.placar[0] == 3 || m.placar[1] == 3); salvar(P, "06pptfim", m, t);

  // Memória: repete certo por 12 rodadas, erra e guarda o recorde.
  m.abrir(MEMORIA, t); bool viu = false;
  while (m.nseq < 13) {
    while (m.mostrando) { m.tick(t += 20); if (m.aceso >= 0 && !viu && m.nseq == 3) { salvar(P, "07memoria", m, t); viu = true; } }
    const int n = m.nseq; for (int i = 0; i < n; i++) m.tecla((Tecla)m.seq[i], t += 300); OK_(m.nseq == n + 1);
  }
  while (m.mostrando) m.tick(t += 20);
  salvar(P, "08memvez", m, t += 500);
  m.tecla((Tecla)((m.seq[0] + 1) % 3), t); OK_(m.fim && m.resultado == 1 && m.recorde == 12); salvar(P, "09memfim", m, t);

  // Número: quem vai pelo meio sempre acerta; segurar o dedo acelera.
  int pior = 0; while (m.tirar() != NADA) {}
  for (int k = 0; k < 500; k++) {
    m.abrir(NUMERO, t); int a = 1, b = 100;
    while (!m.fim) { char s[8]; const int x = (a + b) / 2; snprintf(s, 8, "%d", x); m.dizer(s, t); if (m.fim) break; const Ev e = [&] { Ev u = NADA; for (Ev y; (y = m.tirar()) != NADA;) u = y; return u; }(); if (e == MAIOR) a = x + 1; else if (e == MENOR) b = x - 1; else OK_(false); OK_(m.min == a && m.max == b); if (k == 0 && m.tentativas == 2) salvar(P, "10numero", m, t); }
    OK_(m.resultado == 1); if (m.tentativas > pior) pior = m.tentativas; m.tirar(); while (m.tirar() != NADA) {} m.voltar(t); while (m.tirar() != NADA) {}
  }
  OK_(pior == 7);
  m.abrir(NUMERO, t); m.segurando(true, false); for (int i = 0; i < 150; i++) m.tick(t += 20); m.segurando(false, false); OK_(m.numero > 70);
  while (!m.fim) { m.numero = m.segredo == 1 ? 2 : 1; m.tecla(ENTRA, t); } OK_(m.resultado == -1); salvar(P, "11numfim", m, t);

  // Forca: toda palavra cabe, dá para ganhar letra a letra e falando a palavra; seis erros enforcam.
  for (int i = 0; i < kNPalavras; i++) {
    const std::string w = kPalavras[i].p; OK_(w.size() >= 4 && w.size() <= 11);
    m.abrir(FORCA, t); m.palavra = i;
    std::string b = w; for (char& c : b) { OK_(c >= 'A' && c <= 'Z'); c += 32; }
    if (i % 2) OK_(m.dizer(b.c_str(), t)); else for (char c : b) { const char s[2] = {c, 0}; if (!m.fim) OK_(m.dizer(s, t)); }
    OK_(m.fim && m.resultado == 1); m.voltar(t); while (m.tirar() != NADA) {}
  }
  m.abrir(FORCA, t); m.palavra = 0; while (m.tirar() != NADA) {}
  m.dizer("a", t); OK_(saiu(m, CERTO)); m.dizer("a", t); OK_(saiu(m, INVALIDA)); m.dizer("z", t); OK_(saiu(m, ERRADO));
  for (const char* s : {"x", "y", "w"}) m.dizer(s, t);
  salvar(P, "12forca", m, t); m.dizer("banana", t); m.dizer("k", t); OK_(m.fim && m.resultado == -1); salvar(P, "13forcafim", m, t);
  m.abrir(FORCA, t); for (int i = 0; i < 60 && !m.fim; i++) m.tecla(i % 2 ? ENTRA : BAIXO, t); OK_(m.fim);

  // Pong: seguindo a bola com um dedo humano (atraso) dá jogo dos dois lados; ninguém passa da tela.
  int ganhas = 0; const int N = 200; long dur = 0;
  for (int k = 0; k < N; k++) {
    Mesa p(sorte); p.abrir(PONG, t); float visto[16] = {}; int j = 0; const unsigned long t0 = t; int erro = 0;
    while (!p.fim) {
      OK_(t - t0 < 900000);
      if (p.parada) { p.tecla(ENTRA, t); erro = rand() % 19 - 9; }
      visto[j++ % 16] = p.by; const float alvo = visto[j % 16] + 1.5f + erro, c = p.eu + Mesa::RAQ / 2.0f;
      p.segurando(alvo < c - 3, alvo > c + 3);
      p.tick(t += 16);
      OK_(p.eu >= 0 && p.eu <= 50 && p.ela >= 0 && p.ela <= 50 && p.by >= 0 && p.by <= 61.01f);
      if (k == 0 && t - t0 > 2000 && t - t0 < 2020) salvar(P, "14pong", p, t);
      while (p.tirar() != NADA) {}
    }
    dur += t - t0; if (p.resultado > 0) ganhas++; if (k == 0) salvar(P, "15pongfim", p, t);
  }
  printf("pong: a pessoa ganha %d de %d, %.0f s por partida\n", ganhas, N, dur / 1000.0 / N);
  OK_(ganhas > N / 5 && ganhas < N * 4 / 5);

  // Esquecido, fecha sozinho; e o relógio dando a volta não fecha nem trava.
  m.abrir(NUMERO, t); m.tick(t += 1000); OK_(m.ativo()); m.tick(t += Mesa::PARADO_MS + 1000); OK_(!m.ativo());
  Mesa w(sorte); unsigned long z = (unsigned long)-500; w.abrir(VELHA, z); w.tick(z); w.dizer("1", z); for (int i = 0; i < 30; i++) w.tick(z += 100); OK_(w.ativo() && !w.vezDela);
  puts("jogos ok");
}
