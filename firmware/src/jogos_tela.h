#pragma once
// jogos_tela.h — desenho dos jogos no OLED 128x64. Só usa o que o teste de PC também tem.
#include <Adafruit_SSD1306.h>
#include "icons_font.h"
#include "jogos_logic.h"

namespace jogos {

class Tela {
 public:
  explicit Tela(Adafruit_SSD1306& d) : d_(d) {}

  void desenhar(const Mesa& m, unsigned long agora) {
    agora_ = agora;
    d_.clearDisplay();
    switch (m.qual) {
      case MENU: menu(m); break;
      case VELHA: velha(m); break;
      case PPT: ppt(m); break;
      case MEMORIA: memoria(m); break;
      case NUMERO: numero(m); break;
      case FORCA: forca(m); break;
      case PONG: pong(m); break;
      default: break;
    }
  }

 private:
  Adafruit_SSD1306& d_;
  unsigned long agora_ = 0;

  void caixa(int x, int y, int w, int h, int c = 1) { for (int i = 0; i < h; i++) d_.drawFastHLine(x, y + i, w, c); }
  void borda(int x, int y, int w, int h) { d_.drawFastHLine(x, y, w, 1); d_.drawFastHLine(x, y + h - 1, w, 1); d_.drawFastVLine(x, y, h, 1); d_.drawFastVLine(x + w - 1, y, h, 1); }
  static int largura(const char* t, int e) { return (int)strlen(t) * 4 * e - e; }
  void letra(int x, int y, char c, int e, int cor = 1) {
    if (c < 32 || c > 90) return;
    for (int l = 0; l < 5; l++) for (int k = 0; k < 3; k++) if (G_FONT[c - 32][l] >> (2 - k) & 1) caixa(x + k * e, y + l * e, e, e, cor);
  }
  void texto(int x, int y, const char* t, int e = 1, int cor = 1) { for (; *t; t++, x += 4 * e) letra(x, y, *t, e, cor); }
  void meio(int cx, int y, const char* t, int e = 1, int cor = 1) { texto(cx - largura(t, e) / 2, y, t, e, cor); }
  void placar(const Mesa& m, int cx, int y) { char b[16]; snprintf(b, sizeof b, "%d X %d", m.placar[0], m.placar[1]); meio(cx, y, b, 1); }
  bool pisca(int ms) const { return agora_ / ms % 2; }

  /** O olho dela, pequeno: h > 0 contente, h < 0 brava. dx olha para o tabuleiro. */
  void olho(int cx, int cy, int h, int dx) {
    const bool fechado = agora_ % 3700 < 130;
    d_.drawCircle(cx, cy, 11, 1);
    if (fechado) { d_.drawFastHLine(cx - 9, cy, 19, 1); return; }
    d_.fillCircle(cx + dx / 2, cy, 7, 1);
    d_.fillCircle(cx + dx, cy, 3, 0);
    if (h < 0) for (int i = -12; i <= 12; i++) d_.drawFastVLine(cx + i, cy - 12, 8 + i / 4, 0);
    if (h > 0) for (int i = -12; i <= 12; i++) { const int a = i * i / 24; d_.drawFastVLine(cx + i, cy + 3 + a, 12, 0); }
  }
  /** Faixa embaixo com o resultado; por cima do jogo. */
  void resultado(const Mesa& m, const char* t) {
    caixa(0, 45, 128, 19, 0); d_.drawFastHLine(0, 45, 128, 1);
    meio(64, 48, t, 2);
    if (pisca(600)) meio(64, 59, "BOOT JOGA OUTRA", 1);
  }
  static const char* quem(const Mesa& m) { return m.resultado > 0 ? "VOCE GANHOU" : m.resultado < 0 ? "EU GANHEI" : "DEU VELHA"; }

  void menu(const Mesa& m) {
    static const char* const t[] = {"VELHA", "PEDRA PAPEL", "MEMORIA", "NUMERO", "FORCA", "PONG", "SAIR"};
    texto(2, 1, "JOGOS"); texto(80, 1, "BOOT ESCOLHE"); d_.drawFastHLine(0, 8, 128, 1);
    meio(64, 14, t[(m.menu + 6) % 7]);
    caixa(8, 24, 112, 18); meio(64, 28, t[m.menu], 2, 0);
    meio(64, 48, t[(m.menu + 1) % 7]);
    seta(3, 33, -1, 1); seta(124, 33, 1, 1);
    for (int i = 0; i < 7; i++) caixa(44 + i * 6, 59, i == m.menu ? 4 : 2, 2);
  }
  /** Triângulo: d = -1 para cima, 1 para baixo. */
  void seta(int cx, int cy, int d, int c, int r = 3) { for (int i = 0; i <= r; i++) d_.drawFastHLine(cx - i, cy + d * (r / 2 - i), 2 * i + 1, c); }

  void velha(const Mesa& m) {
    for (int k = 1; k < 3; k++) { d_.drawFastVLine(1 + k * 21, 0, 64, 1); d_.drawFastHLine(1, k * 21, 63, 1); }
    static const uint8_t L[8][3] = {{0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {0, 3, 6}, {1, 4, 7}, {2, 5, 8}, {0, 4, 8}, {2, 4, 6}};
    for (int i = 0; i < 9; i++) {
      const int cx = 11 + i % 3 * 21, cy = 10 + i / 3 * 21;
      const bool minha = m.fim && m.linha >= 0 && m.resultado && (L[m.linha][0] == i || L[m.linha][1] == i || L[m.linha][2] == i);
      if (m.casa[i]) {
        if (minha && pisca(250)) continue;
        if (m.casa[i] == 1) for (int g = 0; g < 2; g++) { d_.drawLine(cx - 6 + g, cy - 6, cx + 5 + g, cy + 6, 1); d_.drawLine(cx + 5 + g, cy - 6, cx - 6 + g, cy + 6, 1); }
        else { d_.drawCircle(cx, cy, 7, 1); d_.drawCircle(cx, cy, 6, 1); }
      } else {
        const char n[2] = {(char)('1' + i), 0};
        if (!m.fim && !m.vezDela && i == m.cursor) { caixa(cx - 8, cy - 8, 17, 17, 1); texto(cx - 3, cy - 5, n, 2, 0); }
        else texto(cx - 1, cy - 2, n, 1);
      }
    }
    olho(96, 14, m.fim ? -m.resultado : 0, m.vezDela ? -4 : 0);
    if (!m.fim) meio(96, 31, m.vezDela ? "PENSANDO" : "SUA VEZ", 1);
    else { meio(96, 29, m.resultado > 0 ? "VOCE" : m.resultado < 0 ? "EU" : "DEU", 2); meio(96, 41, m.resultado ? (m.resultado > 0 ? "GANHOU" : "GANHEI") : "VELHA", 2); }
    if (m.fim) { if (pisca(600)) meio(96, 58, "BOOT JOGA OUTRA"); } else { meio(96, 45, "VOCE X EU"); placar(m, 96, 53); }
  }

  void maoDe(int q, int cx, int cy) {
    if (q == 0) { d_.fillCircle(cx, cy + 1, 10, 1); d_.fillCircle(cx + 5, cy + 4, 8, 1); d_.drawLine(cx - 5, cy - 3, cx - 1, cy - 6, 0); }
    else if (q == 1) { borda(cx - 9, cy - 11, 19, 23); for (int i = 0; i < 4; i++) d_.drawFastHLine(cx - 6, cy - 6 + i * 4, 13, 1); }
    else {
      for (int g = 0; g < 2; g++) { d_.drawLine(cx - 7 + g, cy - 11, cx + 4 + g, cy + 5, 1); d_.drawLine(cx + 6 + g, cy - 11, cx - 5 + g, cy + 5, 1); }
      d_.drawCircle(cx - 6, cy + 8, 4, 1); d_.drawCircle(cx + 7, cy + 8, 4, 1);
    }
  }
  void ppt(const Mesa& m) {
    static const char* const n[] = {"PEDRA", "PAPEL", "TESOURA"};
    if (m.fase == Mesa::ESCOLHE && !m.fim) {
      placar(m, 64, 0);
      for (int i = 0; i < 3; i++) { const int cx = 21 + i * 43; maoDe(i, cx, 27); if (i == m.mao) { borda(cx - 19, 10, 39, 35); borda(cx - 18, 11, 37, 33); } }
      meio(64, 51, n[m.mao], 2);
      return;
    }
    texto(8, 0, "VOCE"); texto(112, 0, "EU"); placar(m, 64, 0);
    if (m.fase == Mesa::CONTA) {
      const int f = m.fracao(agora_), k = f > 800 ? 0 : f > 400 ? 1 : 2;
      const int pulo = f % 400 > 200 ? -4 : 0;
      maoDe(0, 24, 28 + pulo); maoDe(0, 100, 28 + pulo);
      const char c[2] = {(char)('3' - k), 0};
      meio(64, 20, c, 4);
      return;
    }
    maoDe(m.mao, 24, 24); maoDe(m.dela, 100, 24); meio(64, 19, "X", 2);
    if (m.fim) resultado(m, quem(m));
    else meio(64, 48, m.rodada > 0 ? "PONTO SEU" : m.rodada < 0 ? "PONTO MEU" : "EMPATE", 2);
  }

  void memoria(const Mesa& m) {
    char b[24];
    snprintf(b, sizeof b, "PONTOS %d", m.fim ? m.placar[0] : m.nseq - 1); texto(1, 0, b);
    snprintf(b, sizeof b, "RECORDE %d", m.recorde); texto(127 - largura(b, 1), 0, b);
    for (int i = 0; i < 3; i++) {
      // Na ordem dos botões: cima, ENTRA, baixo.
      const int q = i == 0 ? CIMA : i == 1 ? ENTRA : BAIXO, cx = 22 + i * 42, c = m.aceso == q ? 0 : 1;
      if (!c) caixa(cx - 18, 9, 37, 34); else borda(cx - 18, 9, 37, 34);
      if (q == ENTRA) { d_.fillCircle(cx, 26, 8, c); } else seta(cx, 26, q == CIMA ? -1 : 1, c, 10);
    }
    if (m.fim) { snprintf(b, sizeof b, m.resultado > 0 ? "RECORDE %d" : "ERROU  %d", m.placar[0]); resultado(m, b); }
    else meio(64, 50, m.mostrando ? "OLHE" : "REPITA", 2);
  }

  void numero(const Mesa& m) {
    char b[24];
    if (m.fim) {
      snprintf(b, sizeof b, "%d", m.segredo); meio(64, 6, b, 6);
      resultado(m, m.resultado > 0 ? "ACERTOU" : "ERA ESSE"); return;
    }
    snprintf(b, sizeof b, "DE %d A %d", m.min, m.max); meio(64, 0, b);
    seta(64, 11, -1, 1); snprintf(b, sizeof b, "%d", m.numero); meio(64, 17, b, 5); seta(64, 47, 1, 1);
    snprintf(b, sizeof b, "FALTAM %d", Mesa::TENTATIVAS - m.tentativas); meio(64, 56, b);
    olho(14, 30, 0, m.numero > 50 ? 3 : -3);
  }

  void forca(const Mesa& m) {
    d_.drawFastHLine(2, 43, 22, 1); d_.drawFastVLine(6, 2, 41, 1); d_.drawFastHLine(6, 2, 19, 1); d_.drawFastVLine(24, 2, 5, 1);
    const int e = m.erros;
    if (e > 0) d_.drawCircle(24, 11, 4, 1);
    if (e > 1) d_.drawFastVLine(24, 15, 13, 1);
    if (e > 2) d_.drawLine(24, 18, 18, 24, 1);
    if (e > 3) d_.drawLine(24, 18, 30, 24, 1);
    if (e > 4) d_.drawLine(24, 28, 19, 37, 1);
    if (e > 5) d_.drawLine(24, 28, 29, 37, 1);
    const Palavra& p = kPalavras[m.palavra];
    texto(38, 0, p.dica);
    const int n = (int)strlen(p.p);
    for (int i = 0; i < n; i++) {
      const int x = 38 + i * 8;
      if (m.revelada(p.p[i]) || m.fim) letra(x, 12, p.p[i], 2);
      d_.drawFastHLine(x, 24, 6, 1);
    }
    if (m.fim) { resultado(m, m.resultado > 0 ? "VOCE GANHOU" : "ENFORCADO"); return; }
    for (int i = 0, k = 0; i < 26; i++) if (m.usadas >> i & 1 && !strchr(p.p, 'A' + i)) letra(38 + k++ * 6, 32, 'A' + i, 1);
    for (int k = -4; k <= 4; k++) {
      const int l = (m.letra + 26 + k) % 26, cx = 64 + k * 14;
      if (!k) { caixa(cx - 6, 47, 13, 16); letra(cx - 2, 50, 'A' + l, 2, 0); }
      else if (m.usadas >> l & 1) d_.drawFastHLine(cx - 1, 55, 3, 1);
      else letra(cx - 2, 50, 'A' + l, 2);
    }
  }

  void pong(const Mesa& m) {
    char b[8];
    for (int y = 1; y < 64; y += 6) d_.drawFastVLine(63, y, 3, 1);
    snprintf(b, sizeof b, "%d", m.placar[0]); meio(48, 2, b, 2); snprintf(b, sizeof b, "%d", m.placar[1]); meio(80, 2, b, 2);
    caixa(1, (int)m.eu, 3, Mesa::RAQ); caixa(124, (int)m.ela, 3, Mesa::RAQ);
    if (m.fim) { resultado(m, quem(m)); return; }
    caixa((int)m.bx, (int)m.by, 3, 3);
    if (m.parada && pisca(500)) meio(64, 50, "BOOT SACA", 1);
  }
};

}  // namespace jogos
