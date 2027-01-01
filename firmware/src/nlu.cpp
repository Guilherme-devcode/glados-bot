// nlu.cpp — compreensão de frases em pt-BR, local. Veja nlu.h.
#include "nlu.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace nlu {

namespace {

const int kTok = 48;      // máximo de palavras
const int kTokLen = 24;   // tamanho máximo de cada palavra

struct F {
  char tok[kTok][kTokLen];
  int n = 0;
};

// ======================================================================
// 1. Normalização
// ======================================================================

bool isDig(char c) { return c >= '0' && c <= '9'; }
bool isAlp(char c) { return c >= 'a' && c <= 'z'; }

// UTF-8 -> ASCII minúsculo (acentos viram a letra simples; o resto vira espaço).
void paraAscii(const char* in, char* out, size_t cap) {
  size_t o = 0;
  for (size_t i = 0; in[i] && o + 1 < cap; i++) {
    unsigned char c = (unsigned char)in[i];
    if (c < 0x80) { out[o++] = (c >= 'A' && c <= 'Z') ? (char)(c + 32) : (char)c; continue; }
    if (c == 0xC3 && in[i + 1]) {
      unsigned char d = (unsigned char)in[++i];
      char m = ' ';
      if ((d >= 0x80 && d <= 0x85) || (d >= 0xA0 && d <= 0xA5)) m = 'a';
      else if (d == 0x87 || d == 0xA7) m = 'c';
      else if ((d >= 0x88 && d <= 0x8B) || (d >= 0xA8 && d <= 0xAB)) m = 'e';
      else if ((d >= 0x8C && d <= 0x8F) || (d >= 0xAC && d <= 0xAF)) m = 'i';
      else if (d == 0x91 || d == 0xB1) m = 'n';
      else if ((d >= 0x92 && d <= 0x96) || (d >= 0xB2 && d <= 0xB6)) m = 'o';
      else if ((d >= 0x99 && d <= 0x9C) || (d >= 0xB9 && d <= 0xBC)) m = 'u';
      out[o++] = m;
      continue;
    }
    // outro caractere multibyte (emoji, símbolo): vira espaço
    while (((unsigned char)in[i + 1] & 0xC0) == 0x80) i++;
    out[o++] = ' ';
  }
  out[o] = 0;
}

// Limpa pontuação mantendo o que importa para números, datas, horas e contas.
void limpar(const char* in, char* out, size_t cap) {
  size_t o = 0;
  size_t n = strlen(in);
  auto put = [&](char c) { if (o + 2 < cap) out[o++] = c; };
  for (size_t i = 0; i < n; i++) {
    char c = in[i];
    char prev = i ? in[i - 1] : ' ';
    char next = (i + 1 < n) ? in[i + 1] : ' ';
    if (isAlp(c) || isDig(c)) { put(c); continue; }
    switch (c) {
      case '.': case ',':
        put((isDig(prev) && isDig(next)) ? '.' : ' ');
        break;
      case ':':
        put((isDig(prev) && isDig(next)) ? ':' : ' ');
        break;
      case '%': case '*': case '^': case '(': case ')': case '/':
        put(c);
        break;
      case '+':
        put('+');
        break;
      case '-': {
        // operador só entre números/parênteses; "meio-dia" vira duas palavras
        size_t p = i; while (p > 0 && in[p - 1] == ' ') p--;
        size_t q = i + 1; while (q < n && in[q] == ' ') q++;
        char pc = p ? in[p - 1] : ' ';
        char nc = q < n ? in[q] : ' ';
        bool antes = isDig(pc) || pc == ')' || pc == '%';
        bool depois = isDig(nc) || nc == '(';
        put((antes && depois) || (depois && !isAlp(pc) && prev == ' ') ? '-' : ' ');
        break;
      }
      default: put(' ');
    }
  }
  out[o] = 0;
}

// Separa em palavras e insere espaço entre dígito e letra ("10min" -> "10 min").
void tokenizar(const char* s, F& f) {
  f.n = 0;
  int len = 0;
  char cur[kTokLen];
  char last = ' ';
  auto flush = [&]() {
    if (len > 0 && f.n < kTok) { cur[len] = 0; strcpy(f.tok[f.n++], cur); }
    len = 0;
  };
  for (size_t i = 0;; i++) {
    char c = s[i];
    if (c == 0 || c == ' ') { flush(); if (!c) break; last = ' '; continue; }
    // dígito<->letra: quebra (mas "7:30" e "25/12" ficam inteiros)
    if (len > 0 && ((isDig(last) && isAlp(c)) || (isAlp(last) && isDig(c)))) flush();
    if (len < kTokLen - 1) cur[len++] = c;
    last = c;
  }
}

struct Troca { const char* de; const char* para; };
const Troca kTrocas[] = {
  {"vc", "voce"}, {"vcs", "voces"}, {"c", "c"}, {"pq", "porque"}, {"q", "que"}, {"tb", "tambem"},
  {"tbm", "tambem"}, {"blz", "beleza"}, {"vlw", "valeu"}, {"flw", "tchau"}, {"td", "tudo"},
  {"hj", "hoje"}, {"pra", "para"}, {"pro", "para"}, {"ta", "esta"}, {"tah", "esta"}, {"qnt", "quanto"},
  {"qto", "quanto"}, {"qnts", "quantos"}, {"qts", "quantos"}, {"obg", "obrigado"}, {"obgd", "obrigado"},
  {"brigado", "obrigado"}, {"brigada", "obrigada"}, {"oie", "oi"}, {"opa", "oi"}, {"ola", "oi"},
  {"eae", "oi"}, {"msg", "mensagem"}, {"min", "min"}, {"horario", "horario"}, {"cade", "cade"},
};

void aplicarTrocas(F& f) {
  const char* descartar[] = {"pfv", "pf", "favor", "porfavor"};
  int o = 0;
  for (int i = 0; i < f.n; i++) {
    bool drop = false;
    for (const char* d : descartar) if (!strcmp(f.tok[i], d)) drop = true;
    if (drop) continue;
    for (const Troca& t : kTrocas)
      if (!strcmp(f.tok[i], t.de)) { strcpy(f.tok[i], t.para); break; }
    if (o != i) strcpy(f.tok[o], f.tok[i]);
    o++;
  }
  f.n = o;
}

// ---- números por extenso ----
struct Num { const char* w; int v; };
const Num kNum[] = {
  {"zero", 0}, {"um", 1}, {"uma", 1}, {"dois", 2}, {"duas", 2}, {"tres", 3}, {"quatro", 4}, {"cinco", 5},
  {"seis", 6}, {"sete", 7}, {"oito", 8}, {"nove", 9}, {"dez", 10}, {"onze", 11}, {"doze", 12},
  {"treze", 13}, {"catorze", 14}, {"quatorze", 14}, {"quinze", 15}, {"dezesseis", 16},
  {"dezessete", 17}, {"dezoito", 18}, {"dezenove", 19}, {"vinte", 20}, {"trinta", 30},
  {"quarenta", 40}, {"cinquenta", 50}, {"sessenta", 60}, {"setenta", 70}, {"oitenta", 80},
  {"noventa", 90}, {"cem", 100}, {"cento", 100}, {"duzentos", 200}, {"duzentas", 200},
  {"trezentos", 300}, {"quatrocentos", 400}, {"quinhentos", 500}, {"seiscentos", 600},
  {"setecentos", 700}, {"oitocentos", 800}, {"novecentos", 900},
};

int valorExtenso(const char* t) {
  for (const Num& n : kNum) if (!strcmp(t, n.w)) return n.v;
  return -1;
}

bool unidadeNome(const char* t) {
  static const char* us[] = {"hora", "horas", "minuto", "minutos", "segundo", "segundos", "dia", "dias", "semana", "semanas", "mes", "meses",
                             "ano", "anos", "metro", "metros", "quilo", "quilos", "km", "grau", "graus", "real", "reais", "libra", "libras",
                             "lado", "lados", "face", "faces", "caractere", "caracteres", "milha", "milhas", "min", "h"};
  for (const char* u : us) if (!strcmp(t, u)) return true;
  return false;
}
bool matOp(const char* t) {
  static const char* os[] = {"mais", "menos", "vezes", "x", "dividido", "elevado", "multiplicado", "sobre", "e", "ou"};
  for (const char* o : os) if (!strcmp(t, o)) return true;
  return false;
}

void numerosPorExtenso(F& f) {
  F g; g.n = 0;
  auto add = [&](const char* s) { if (g.n < kTok) { strncpy(g.tok[g.n], s, kTokLen - 1); g.tok[g.n][kTokLen - 1] = 0; g.n++; } };
  for (int i = 0; i < f.n;) {
    const char* t = f.tok[i];
    if (!strcmp(t, "meio") && i + 1 < f.n && !strcmp(f.tok[i + 1], "dia")) { add("12:00"); i += 2; continue; }
    if (!strcmp(t, "meia") && i + 1 < f.n && !strcmp(f.tok[i + 1], "noite")) { add("0:00"); i += 2; continue; }
    if (!strcmp(t, "meia") || !strcmp(t, "meio")) { add("0.5"); i++; continue; }
    bool porCento = !strcmp(t, "cento") && i > 0 && !strcmp(f.tok[i - 1], "por");
    bool artigo = (!strcmp(t, "um") || !strcmp(t, "uma")) && !(
        (i + 1 < f.n && (unidadeNome(f.tok[i + 1]) || matOp(f.tok[i + 1]) ||
                         (!strcmp(f.tok[i + 1], "a") && i + 2 < f.n && (valorExtenso(f.tok[i + 2]) >= 0 || isDig(f.tok[i + 2][0]))))) ||
        (i > 0 && matOp(f.tok[i - 1])));
    if (artigo || porCento) { add(t); i++; continue; }
    if (!strcmp(t, "mil") || valorExtenso(t) >= 0) {
      long total = 0, atual = 0;
      bool algum = false;
      int j = i;
      while (j < f.n) {
        const char* w = f.tok[j];
        if (!strcmp(w, "mil")) { total += (atual ? atual : 1) * 1000; atual = 0; algum = true; j++; continue; }
        int v = valorExtenso(w);
        if (v >= 0) { atual += v; algum = true; j++; continue; }
        // "vinte E cinco": o "e" só liga se vier número depois
        if (!strcmp(w, "e") && algum && j + 1 < f.n &&
            (valorExtenso(f.tok[j + 1]) >= 0 || !strcmp(f.tok[j + 1], "mil")) &&
            valorExtenso(f.tok[j + 1]) != 0) {
          // mas "uma hora e quinze" não é um número só: só junta se a parte
          // anterior for "maior" (centenas/dezenas antes de unidades)
          int ant = valorExtenso(f.tok[j - 1]);
          int prox = valorExtenso(f.tok[j + 1]);
          bool junta = (ant >= 20 && prox >= 0 && prox < 10) || (ant >= 100 && prox >= 0 && prox < 100) ||
                       !strcmp(f.tok[j - 1], "mil");
          if (junta) { j++; continue; }
        }
        break;
      }
      char buf[16];
      snprintf(buf, sizeof(buf), "%ld", total + atual);
      add(buf);
      i = j;
      continue;
    }
    add(t);
    i++;
  }
  f = g;
}

void preparar(const char* frase, F& f) {
  char a[512], b[512];
  paraAscii(frase, a, sizeof(a));
  limpar(a, b, sizeof(b));
  tokenizar(b, f);
  aplicarTrocas(f);
  numerosPorExtenso(f);
}

// ======================================================================
// 2. Busca de palavras-chave
// ======================================================================

bool umErro(const char* a, const char* b) {  // distância de edição <= 1
  int la = (int)strlen(a), lb = (int)strlen(b);
  if (abs(la - lb) > 1) return false;
  int i = 0, j = 0, erros = 0;
  while (i < la && j < lb) {
    if (a[i] == b[j]) { i++; j++; continue; }
    if (++erros > 1) return false;
    if (la > lb) i++;
    else if (lb > la) j++;
    else { i++; j++; }
  }
  if (i < la || j < lb) erros++;
  return erros <= 1;
}

bool palavraCasa(const char* tok, const char* pw) {
  size_t lp = strlen(pw);
  if (lp && pw[lp - 1] == '*') return strncmp(tok, pw, lp - 1) == 0;
  if (!strcmp(tok, pw)) return true;
  return lp >= 6 && strlen(tok) >= 6 && umErro(tok, pw);  // tolera 1 erro de digitação
}

// spec: alternativas separadas por '|'; cada alternativa, palavras separadas
// por espaço (consecutivas); 'palavra*' casa por prefixo.
int pos(const F& f, const char* spec, int* outLen = nullptr) {
  char buf[256];
  strncpy(buf, spec, sizeof(buf) - 1); buf[sizeof(buf) - 1] = 0;
  int best = -1, bestLen = 0;
  for (char* alt = buf; alt;) {
    char* bar = strchr(alt, '|');
    if (bar) *bar = 0;
    char copia[128]; strncpy(copia, alt, sizeof(copia) - 1); copia[sizeof(copia) - 1] = 0;
    const char* w[8]; int nw = 0;
    for (char* p = strtok(copia, " "); p && nw < 8; p = strtok(nullptr, " ")) w[nw++] = p;
    if (nw > 0) {
      for (int s = 0; s + nw <= f.n; s++) {
        bool ok = true;
        for (int k = 0; k < nw && ok; k++) ok = palavraCasa(f.tok[s + k], w[k]);
        if (ok) { if (best < 0 || s < best) { best = s; bestLen = nw; } break; }
      }
    }
    alt = bar ? bar + 1 : nullptr;
  }
  if (outLen) *outLen = bestLen;
  return best;
}
bool has(const F& f, const char* spec) { return pos(f, spec) >= 0; }

bool ehNumero(const char* t, double& v) {
  if (!isDig(t[0]) && !(t[0] == '-' && isDig(t[1]))) return false;
  for (const char* p = t + (t[0] == '-'); *p; p++) if (!isDig(*p) && *p != '.') return false;
  v = atof(t);
  return true;
}

// primeiro número a partir de `de`; devolve o índice (ou -1)
int proximoNumero(const F& f, int de, double& v) {
  for (int i = de; i < f.n; i++) if (ehNumero(f.tok[i], v)) return i;
  return -1;
}

void juntar(const F& f, const bool* fora, int ini, char* out, size_t cap) {
  out[0] = 0;
  size_t o = 0;
  for (int i = ini; i < f.n; i++) {
    if (fora && fora[i]) continue;
    size_t l = strlen(f.tok[i]);
    if (o + l + 2 >= cap) break;
    if (o) out[o++] = ' ';
    memcpy(out + o, f.tok[i], l); o += l;
  }
  out[o] = 0;
}

void copiar(char* dst, size_t cap, const char* src) {
  strncpy(dst, src, cap - 1); dst[cap - 1] = 0;
}

// ======================================================================
// 3. Durações e horários
// ======================================================================

long unidadeSeg(const char* t) {
  if (palavraCasa(t, "segundo*") || !strcmp(t, "seg") || !strcmp(t, "segs") || !strcmp(t, "s") || !strcmp(t, "sec")) return 1;
  if (palavraCasa(t, "minuto*") || !strcmp(t, "min") || !strcmp(t, "mins")) return 60;
  if (palavraCasa(t, "hora*") || !strcmp(t, "h") || !strcmp(t, "hr") || !strcmp(t, "hrs")) return 3600;
  return 0;
}

// Soma "1 hora e 30 minutos", "meia hora", "1h30", "uma hora e meia"...
bool duracao(const F& f, int& ini, int& fim, long& seg) {
  seg = 0; ini = -1; fim = -1;
  int i = 0;
  while (i < f.n) {
    double v;
    if (ehNumero(f.tok[i], v) && i + 1 < f.n && unidadeSeg(f.tok[i + 1])) {
      long u = unidadeSeg(f.tok[i + 1]);
      if (u == 3600 && i > 0 && !strcmp(f.tok[i - 1], "as") && ini < 0) { i++; continue; }  // "às 15h" é horário
      if (ini < 0) ini = i;
      seg += (long)(v * (double)u + 0.5);
      fim = i + 1;
      i += 2;
      // "1 hora e meia" / "1 hora e 30" / "1h 30"
      if (u == 3600) {
        int j = i;
        if (j < f.n && !strcmp(f.tok[j], "e")) j++;
        double w;
        if (j < f.n && ehNumero(f.tok[j], w)) {
          if (w == 0.5) { seg += 1800; fim = j; i = j + 1; continue; }
          if (j + 1 >= f.n || !unidadeSeg(f.tok[j + 1])) { seg += (long)(w * 60); fim = j; i = j + 1; continue; }
        }
      }
      if (i < f.n && !strcmp(f.tok[i], "e")) i++;  // liga o próximo par
      continue;
    }
    if (ini >= 0) break;  // fim do grupo
    i++;
  }
  return seg > 0;
}

// "7:30", "as 7", "as 7 e meia", "as 7h30", "as 3 da tarde", "meio dia".
bool horario(const F& f, long& segDia, int& ini, int& fim) {
  for (int i = 0; i < f.n; i++) {
    const char* t = f.tok[i];
    int h = -1, m = 0, fimLocal = i, iniLocal = i;
    char* dp = (char*)strchr(t, ':');
    if (dp && isDig(t[0])) {
      h = atoi(t); m = atoi(dp + 1);
    } else if (!strcmp(t, "as") && i + 1 < f.n) {
      double v;
      if (!ehNumero(f.tok[i + 1], v) || v < 0 || v > 24 || v != floor(v)) continue;
      h = (int)v; fimLocal = i + 1; iniLocal = i;
      int j = i + 2;
      if (j < f.n && (!strcmp(f.tok[j], "h") || !strcmp(f.tok[j], "horas") || !strcmp(f.tok[j], "hora"))) {
        fimLocal = j; j++;
        double w;
        if (j < f.n && ehNumero(f.tok[j], w) && w < 60 && !(j + 1 < f.n && unidadeSeg(f.tok[j + 1]) > 1)) { m = (int)w; fimLocal = j; j++; }
      } else if (j + 1 < f.n && !strcmp(f.tok[j], "e")) {
        double w;
        if (ehNumero(f.tok[j + 1], w)) {
          if (w == 0.5) { m = 30; fimLocal = j + 1; j += 2; }
          else if (w < 60 && !(j + 2 < f.n && unidadeSeg(f.tok[j + 2]))) { m = (int)w; fimLocal = j + 1; j += 2; }
        }
      }
      (void)j;
    } else continue;
    if (h < 0 || h > 24 || m < 0 || m > 59) continue;
    // "da noite / da tarde / da manha"
    int q = fimLocal + 1;
    if (q + 1 < f.n && !strcmp(f.tok[q], "da")) {
      if ((!strcmp(f.tok[q + 1], "noite") || !strcmp(f.tok[q + 1], "tarde")) && h < 12) h += 12, fimLocal = q + 1;
      else if (!strcmp(f.tok[q + 1], "noite") && h == 12) h = 0, fimLocal = q + 1;
      else if (!strcmp(f.tok[q + 1], "manha") || !strcmp(f.tok[q + 1], "madrugada")) fimLocal = q + 1;
    }
    if (h == 24) h = 0;
    segDia = h * 3600L + m * 60L;
    ini = iniLocal; fim = fimLocal;
    return true;
  }
  return false;
}

// ======================================================================
// 4. Calculadora
// ======================================================================

struct Parser {
  const char* s;
  int p = 0;
  bool erro = false;
  void esp() { while (s[p] == ' ') p++; }
  double expr() {
    double v = termo();
    for (;;) {
      esp();
      if (s[p] == '+') { p++; v += termo(); }
      else if (s[p] == '-') { p++; v -= termo(); }
      else return v;
    }
  }
  double termo() {
    double v = potencia();
    for (;;) {
      esp();
      if (s[p] == '*') { p++; v *= potencia(); }
      else if (s[p] == '/') {
        p++; double d = potencia();
        if (d == 0) { erro = true; return 0; }
        v /= d;
      } else return v;
    }
  }
  double potencia() {
    double b = unario();
    esp();
    if (s[p] == '^') { p++; double e = potencia(); return pow(b, e); }
    return b;
  }
  double unario() {
    esp();
    if (s[p] == '-') { p++; return -unario(); }
    if (s[p] == '+') { p++; return unario(); }
    if (s[p] == 'R') {  // raiz quadrada
      p++; double v = unario();
      if (v < 0) { erro = true; return 0; }
      return sqrt(v);
    }
    double v = primario();
    esp();
    while (s[p] == '%') { p++; v /= 100.0; esp(); }
    return v;
  }
  double primario() {
    esp();
    if (s[p] == '(') {
      p++; double v = expr(); esp();
      if (s[p] == ')') p++; else erro = true;
      return v;
    }
    if (isDig(s[p]) || s[p] == '.') {
      char* fim; double v = strtod(s + p, &fim);
      if (fim == s + p) { erro = true; return 0; }
      p = (int)(fim - s);
      return v;
    }
    erro = true;
    return 0;
  }
};

}  // namespace

bool calcular(const char* expressao, double& saida) {
  Parser ps; ps.s = expressao;
  double v = ps.expr();
  ps.esp();
  if (ps.erro || expressao[ps.p] != 0 || isnan(v) || isinf(v)) return false;
  saida = v;
  return true;
}

namespace {

// Monta "50/2", "15%*200", "R144"... a partir das palavras, e calcula.
bool montarConta(const F& f, char* conta, size_t cap, double& out) {
  size_t o = 0;
  bool temNumero = false, temOp = false;
  auto put = [&](const char* s) { size_t l = strlen(s); if (o + l + 1 < cap) { memcpy(conta + o, s, l); o += l; } };
  for (int i = 0; i < f.n; i++) {
    const char* t = f.tok[i];
    double v;
    if (ehNumero(t, v)) { put(t); put(" "); temNumero = true; continue; }
    // token cru com operadores colados: "2+3", "10/2", "(1+2)*3", "20%"
    bool crua = false;
    for (const char* p = t; *p; p++) if (strchr("+-*/^%()", *p)) crua = true;
    bool soExpr = true;
    for (const char* p = t; *p; p++) if (!isDig(*p) && !strchr("+-*/^%().", *p)) soExpr = false;
    if (crua && soExpr) { put(t); put(" "); temOp = true; temNumero = temNumero || isDig(t[0]) || t[0] == '('; continue; }
    if (!strcmp(t, "mais")) { put("+ "); temOp = true; }
    else if (!strcmp(t, "menos")) { put("- "); temOp = true; }
    else if (!strcmp(t, "vezes") || !strcmp(t, "x") || !strcmp(t, "multiplicado")) { put("* "); temOp = true; }
    else if (!strcmp(t, "dividido") || !strcmp(t, "sobre") || !strcmp(t, "dividir")) { put("/ "); temOp = true; }
    else if (!strcmp(t, "elevado") || !strcmp(t, "potencia")) { put("^ "); temOp = true; }
    else if (!strcmp(t, "quadrado")) { put("^ 2 "); temOp = true; }
    else if (!strcmp(t, "cubo")) { put("^ 3 "); temOp = true; }
    else if (!strcmp(t, "raiz")) { put("R "); temOp = true; }
    else if (!strcmp(t, "metade")) { put("0.5 * "); temOp = true; }
    else if (!strcmp(t, "dobro")) { put("2 * "); temOp = true; }
    else if (!strcmp(t, "triplo")) { put("3 * "); temOp = true; }
    else if (!strcmp(t, "cento") && i > 0 && !strcmp(f.tok[i - 1], "por")) { /* "por cento" tratado abaixo */ }
    else if (!strcmp(t, "por") && i + 1 < f.n && !strcmp(f.tok[i + 1], "cento")) { put("% "); temOp = true; i++; }
    else if (!strcmp(t, "de") && i > 0 && (!strcmp(f.tok[i - 1], "cento") || !strcmp(f.tok[i - 1], "%") ||
                                          (strlen(f.tok[i - 1]) > 1 && f.tok[i - 1][strlen(f.tok[i - 1]) - 1] == '%'))) put("* ");
    // demais palavras ("quanto", "e", "quadrada", "a", "por"...) são ignoradas
  }
  conta[o] = 0;
  if (!temNumero || !temOp) return false;
  return calcular(conta, out);
}

// ======================================================================
// 5. Conversões
// ======================================================================

struct Unidade { const char* nome; const char* aliases; int grupo; double fator; };
// grupos: 0 comprimento (base m), 1 massa (base kg), 2 temperatura
const Unidade kUn[] = {
  {"km", "km|quilometro*|kilometro*", 0, 1000.0},
  {"milhas", "milha*|mi|mile*", 0, 1609.344},
  {"m", "metro*", 0, 1.0},
  {"pés", "pe|pes|ft|feet|foot", 0, 0.3048},
  {"cm", "cm|centimetro*", 0, 0.01},
  {"polegadas", "polegada*|inch*", 0, 0.0254},
  {"kg", "kg|quilo*|kilo*|quilograma*", 1, 1.0},
  {"libras", "libra*|lb|lbs", 1, 0.45359237},
  {"g", "g|grama*", 1, 0.001},
  {"onças", "onca*|oz", 1, 0.0283495231},
  {"°C", "celsius|c|centigrado*", 2, 0},
  {"°F", "fahrenheit|f", 2, 0},
  {"K", "kelvin|k", 2, 0},
};
const int kNUn = sizeof(kUn) / sizeof(kUn[0]);

int unidadeDe(const char* tok) {
  F um; um.n = 1; copiar(um.tok[0], kTokLen, tok);
  for (int i = 0; i < kNUn; i++) if (has(um, kUn[i].aliases)) return i;
  return -1;
}

double converterTemp(double v, int de, int para) {
  double c = (de == 10) ? v : (de == 11) ? (v - 32) * 5 / 9 : v - 273.15;
  return (para == 10) ? c : (para == 11) ? c * 9 / 5 + 32 : c + 273.15;
}

bool conversao(const F& f, Resultado& r) {
  double v = 0; int ni = proximoNumero(f, 0, v);
  if (ni < 0) return false;
  int u[4], up[4], nu = 0;
  for (int i = 0; i < f.n && nu < 4; i++) {
    if (i == ni) continue;
    int k = unidadeDe(f.tok[i]);
    if (k >= 0) { u[nu] = k; up[nu] = i; nu++; }
  }
  if (nu < 2 || u[0] == u[1] || kUn[u[0]].grupo != kUn[u[1]].grupo) return false;
  int de = u[0], para = u[1];
  if (ni > up[0] && ni < up[1]) { de = u[1]; para = u[0]; }       // "quantos graus F sao 30 C"
  else if (ni > up[0]) { de = u[1]; para = u[0]; }                // "em f 30 c"
  r.tipo = Tipo::CONVERSAO;
  r.n1 = v; r.a = de; r.b = para;
  if (kUn[de].grupo == 2) r.n2 = converterTemp(v, de, para);
  else r.n2 = v * kUn[de].fator / kUn[para].fator;
  return true;
}

// ======================================================================
// 6. Datas
// ======================================================================

const char* kDiasSemana[] = {"domingo", "segunda", "terca", "quarta", "quinta", "sexta", "sabado"};
const char* kMeses[] = {"janeiro", "fevereiro", "marco", "abril", "maio", "junho", "julho", "agosto",
                        "setembro", "outubro", "novembro", "dezembro"};

bool diasAte(const F& f, Resultado& r) {
  if (!has(f, "quantos dias|quanto tempo|falta*|faltam|dias para|dias ate|dias p")) return false;
  if (!has(f, "falta*|faltam|dias para|dias ate")) return false;
  if (has(f, "natal")) { r.a = 12; r.b = 25; return true; }
  if (has(f, "ano novo|reveillon|virada")) { r.a = 1; r.b = 1; return true; }
  for (int d = 0; d < 7; d++) {
    char spec[32]; snprintf(spec, sizeof(spec), "%s*", kDiasSemana[d]);
    if (has(f, spec)) { r.a = 0; r.b = d; return true; }
  }
  // "25/12" ou "dia 25 de dezembro"
  for (int i = 0; i < f.n; i++) {
    const char* sl = strchr(f.tok[i], '/');
    if (sl && isDig(f.tok[i][0])) {
      int dd = atoi(f.tok[i]), mm = atoi(sl + 1);
      if (dd >= 1 && dd <= 31 && mm >= 1 && mm <= 12) { r.a = mm; r.b = dd; return true; }
    }
    double v;
    if (ehNumero(f.tok[i], v) && i + 2 < f.n && !strcmp(f.tok[i + 1], "de")) {
      for (int m = 0; m < 12; m++) {
        char spec[32]; snprintf(spec, sizeof(spec), "%s", kMeses[m]);
        F um; um.n = 1; copiar(um.tok[0], kTokLen, f.tok[i + 2]);
        if (has(um, spec)) { r.a = m + 1; r.b = (int)v; return true; }
      }
    }
  }
  return false;
}

// ======================================================================
// 7. Extração de texto (rótulo de timer, lembrete...)
// ======================================================================

const char* kLideres =
    "me|lembra|lembre|lembrar|lembrete|lembretes|avisa|avise|avisar|anota|anote|anotar|cria|crie|criar|"
    "novo|nova|1|de|que|para|eu|tenho|preciso|timer|temporizador|alarme|despertador|acorda|acorde|chama|chame|"
    "coloca|coloque|colocar|marca|marque|marcar|agenda|agende|define|defina|configura|configure|programa|"
    "programe|um|uma|o|a|do|da|dentro|daqui|em|por|durante|ate|as|ao|na|no|conta|contagem|regressiva|pode|"
    "podia|poderia|quero|queria|gostaria|ai|e|bota|bote|faz|faca|"
    "da|dar|quando|der|passar|adiciona|adicione|inclui|inclua|lista|na|nesse|neste|amanha|depois|hoje|hj";

bool eLiderTimer(const char* t) {
  static const char* vs[] = {"liga", "ligue", "ligar", "inicia", "inicie", "iniciar", "comeca", "comece", "comecar", "ativa", "ative", "dispara", "dispare"};
  for (const char* v : vs) if (!strcmp(t, v)) return true;
  return false;
}

bool eLider(const char* t) {
  char buf[1024]; strncpy(buf, kLideres, sizeof(buf) - 1); buf[sizeof(buf) - 1] = 0;
  for (char* p = strtok(buf, "|"); p; p = strtok(nullptr, "|")) if (!strcmp(p, t)) return true;
  return false;
}

// Rótulo: o que sobra depois de tirar duração/horário e as palavras de comando.
void extrairRotulo(const F& f, const bool* fora, char* out, size_t cap, bool timer = false) {
  bool marc[kTok];
  for (int i = 0; i < kTok; i++) marc[i] = i < f.n ? fora[i] : false;
  // palavras de comando no começo
  int i = 0;
  while (i < f.n && (marc[i] || eLider(f.tok[i]) || (timer && eLiderTimer(f.tok[i])))) { marc[i] = true; i++; }
  // conectivos soltos no fim
  int j = f.n - 1;
  while (j >= 0 && (marc[j] || !strcmp(f.tok[j], "de") || !strcmp(f.tok[j], "em") || !strcmp(f.tok[j], "daqui") ||
                    !strcmp(f.tok[j], "a") || !strcmp(f.tok[j], "as") || !strcmp(f.tok[j], "por") || !strcmp(f.tok[j], "para") ||
                    !strcmp(f.tok[j], "dentro") || !strcmp(f.tok[j], "na") || !strcmp(f.tok[j], "lista") || !strcmp(f.tok[j], "compras") ||
                    !strcmp(f.tok[j], "minha"))) { marc[j] = true; j--; }
  juntar(f, marc, 0, out, cap);
}

void marcarIntervalo(bool* m, int ini, int fim) {
  for (int i = ini; i <= fim && i < kTok; i++) if (i >= 0) m[i] = true;
}

// marca também "daqui a" / "em" / "dentro de" / "por" antes da duração
void marcarConectivos(const F& f, bool* m, int ini) {
  int i = ini - 1;
  for (int k = 0; k < 2 && i >= 0; k++, i--) {
    const char* t = f.tok[i];
    if (!strcmp(t, "daqui") || !strcmp(t, "a") || !strcmp(t, "em") || !strcmp(t, "dentro") ||
        !strcmp(t, "de") || !strcmp(t, "por") || !strcmp(t, "durante") || !strcmp(t, "ate") ||
        !strcmp(t, "para") || !strcmp(t, "as") || !strcmp(t, "ao")) m[i] = true;
    else break;
  }
}

long segAteHorario(const Contexto& ctx, long hSeg, int diasOff, bool& semRelogio) {
  if (ctx.segDia < 0) { semRelogio = true; return 0; }
  long d = hSeg - ctx.segDia;
  if (diasOff == 0) { if (d <= 0) d += 86400; }
  else d += diasOff * 86400L;
  return d;
}

// ======================================================================
// 8. Expressões simples auxiliares
// ======================================================================

int indiceEmocao(const F& f, char* nome, size_t cap) {
  struct E { const char* spec; const char* nome; };
  static const E es[] = {
    {"brava|bravo|raiva|irritada|irritado|furiosa|nervosa|zangada|puta", "brava"},
    {"feliz|alegre|contente|sorrindo|sorriso|animada|empolgada", "feliz"},
    {"curiosa|curiosidade|intrigada", "curiosa"},
    {"sonolenta|sono|cansada|dormindo|sonolento", "sonolenta"},
    {"surpresa|surpreso|chocada", "surpresa"},
    {"entediada|tedio|entediado|de saco cheio|cansada de tudo", "entediada"},
    {"carinhosa|fofa|amorosa|carinho", "carinhosa"},
    {"triste|tristeza|tristonha|chateada", "triste"},
    {"desconfiada|desconfiado|desconfianca", "desconfiada"},
    {"apaixonada|apaixonado", "apaixonada"},
    {"tonta|tonto|zonza", "tonta"},
    {"assustada|assustado|susto", "assustada"},
    {"convencida|convencido|metida", "convencida"},
    {"festeira|festeiro|de festa|parabens", "festeira"},
    {"rindo|risada|gargalhada", "rindo"},
    {"maravilhada|maravilhado|encantada|encantado", "maravilhada"},
    {"descolada|descolado|oculos escuros", "descolada"},
    {"chorosa|choroso|chorando", "chorosa"},
    {"envergonhada|envergonhado|vergonha|timida", "envergonhada"},
    {"neutra|normal|seria|serio", "neutra"},
  };
  for (const E& e : es) if (has(f, e.spec)) { copiar(nome, cap, e.nome); return 1; }
  return 0;
}

}  // namespace

// ======================================================================
// 9. O entendimento
// ======================================================================

bool entender(const char* frase, const Contexto& ctx, Resultado& r) {
  r = Resultado();
  F f;
  preparar(frase, f);
  if (f.n == 0) return false;

  bool fora[kTok]; memset(fora, 0, sizeof(fora));
  long durSeg = 0; int dIni = -1, dFim = -1;
  bool temDur = duracao(f, dIni, dFim, durSeg);
  long hSeg = 0; int hIni = -1, hFim = -1;
  bool temHor = !temDur && horario(f, hSeg, hIni, hFim);

  int diasOff = 0;
  {
    int ln_ = 0;
    int pd = pos(f, "depois de amanha", &ln_);
    if (pd >= 0) { diasOff = 2; marcarIntervalo(fora, pd, pd + ln_ - 1); }
    else { pd = pos(f, "amanha"); if (pd >= 0) { diasOff = 1; fora[pd] = true; } }
  }
  const bool pedeTimerPalavra = has(f, "timer|temporizador|alarme|despertador|contagem regressiva");
  const bool cancela = has(f, "cancela*|cancele|cancelar|parar|pare|desliga*|apaga*|apague|remove*|deleta*|exclui*|esquece|zera*|desativa*|encerra*") || pos(f, "para") == 0;

  // ---------- pomodoro ----------
  if (has(f, "pomodoro*|modo foco|sessao de foco") && !has(f, "o que e|explica*|significa|como funciona|para que serve")) {
    if (cancela && !has(f, "quanto|falta*|status|como esta")) { r.tipo = Tipo::POMODORO_PARAR; return true; }
    if (has(f, "quanto|falta*|status|como esta|como vai")) { r.tipo = Tipo::POMODORO_STATUS; return true; }
    r.tipo = Tipo::POMODORO_INICIAR;
    double a = -1, b = -1;
    int i1 = proximoNumero(f, 0, a);
    if (i1 >= 0 && i1 + 1 < f.n && palavraCasa(f.tok[i1 + 1], "pomodoro*")) i1 = proximoNumero(f, i1 + 1, a);
    if (i1 >= 0) { proximoNumero(f, i1 + 1, b); }
    r.a = (int)a; r.b = (int)b;
    return true;
  }

  // ---------- reunião / silêncio ----------
  if (has(f, "pode falar|ja pode falar|voltar a falar|pode voltar a falar")) { r.tipo = Tipo::REUNIAO_FIM; return true; }
  if (!has(f, "lembr*|lembrete*|anota*|agenda*|marca|marque|timer|alarme|acorda|despertador") &&
      has(f, "reuniao*|meeting|call|chamada de video|modo silencio|fica quieta|fica quieto|fique quieta|fique quieto|silencio")) {
    if (has(f, "fim|acabou|terminou|encerr*|saiu|sai|acabar|voltar|volta|pode falar|ja acabou")) { r.tipo = Tipo::REUNIAO_FIM; return true; }
    double vr;
    if (temDur || proximoNumero(f, 0, vr) >= 0 ||
        has(f, "vou|entrar|entrando|tenho|modo|inicia*|comeca*|estou|em reuniao|silencio|quieta|quieto|call|meeting")) {
      r.tipo = Tipo::REUNIAO_INICIAR;
      r.seg = temDur ? durSeg : 30 * 60;
      return true;
    }
  }

  // ---------- cronômetro (sem prazo) ----------
  if (has(f, "cronometro|cronometrar|cronometra*") && !temDur) {
    if (has(f, "parar|para|pare|fim|stop|quanto|resultado|marca|deu")) { r.tipo = Tipo::CRONOMETRO_PARAR; return true; }
    r.tipo = Tipo::CRONOMETRO_INICIAR; return true;
  }

  // ---------- lembretes: listar / limpar ----------
  const bool listaCompras = has(f, "na lista|na minha lista|lista de compras|na lista de compras") && has(f, "adiciona*|adicione|coloca|poe|bota|anota*|inclui*|inclua|bote|coloque");
  const bool pedeLembrete = listaCompras || has(f, "lembr*|lembrete*|anota*|anote|anotar|compromisso*|tarefa*|agenda|agende|agendar|marca|marque|marcar");
  if (f.n <= 2 && has(f, "lembretes|tarefas|compromissos|agenda")) { r.tipo = Tipo::LEMBRETES_LISTAR; return true; }
  if (has(f, "lembrete*|tarefa*|compromisso*|agenda") && !temDur && !temHor) {
    if (has(f, "apaga*|apague|limpa*|limpe|remove*|deleta*|exclui*|zera*|esquece")) { r.tipo = Tipo::LEMBRETES_LIMPAR; return true; }
    if (has(f, "meus|quais|mostra*|lista*|listar|ler|le|ver|tenho|tem|hoje") && !has(f, "novo|nova|cria*|crie")) {
      r.tipo = Tipo::LEMBRETES_LISTAR; return true;
    }
  }

  // ---------- aprender: "lembre que minha cor favorita e azul" ----------
  if (f.n >= 4 && (!strcmp(f.tok[0], "lembre") || !strcmp(f.tok[0], "lembra") || !strcmp(f.tok[0], "aprenda") ||
                   !strcmp(f.tok[0], "saiba") || !strcmp(f.tok[0], "guarde") || !strcmp(f.tok[0], "memorize") ||
                   !strcmp(f.tok[0], "anote")) && !strcmp(f.tok[1], "que") && !temDur && !temHor) {
    int sep = -1;
    for (int i = 3; i < f.n; i++) if (!strcmp(f.tok[i], "e") || !strcmp(f.tok[i], "sao") || !strcmp(f.tok[i], "eh")) { sep = i; break; }
    if (sep > 2) {
      bool m1[kTok]; memset(m1, 0, sizeof(m1));
      int ini = 2;
      if (!strcmp(f.tok[ini], "meu") || !strcmp(f.tok[ini], "minha") || !strcmp(f.tok[ini], "meus") || !strcmp(f.tok[ini], "minhas") ||
          !strcmp(f.tok[ini], "o") || !strcmp(f.tok[ini], "a")) ini++;
      F ch; ch.n = 0;
      for (int i = ini; i < sep && ch.n < kTok; i++) copiar(ch.tok[ch.n++], kTokLen, f.tok[i]);
      F vl; vl.n = 0;
      for (int i = sep + 1; i < f.n && vl.n < kTok; i++) copiar(vl.tok[vl.n++], kTokLen, f.tok[i]);
      if (ch.n > 0 && vl.n > 0) {
        r.tipo = Tipo::APRENDER;
        juntar(ch, nullptr, 0, r.texto, sizeof(r.texto));
        juntar(vl, nullptr, 0, r.texto2, sizeof(r.texto2));
        return true;
      }
    }
  }

  // ---------- timers e alarmes ----------
  const bool pedeAcordar = has(f, "me acorda|me acorde|acorda|despertador");
  const bool pedeAvisar = has(f, "me avisa|me avise|me chama|me chame|avisa|avise|chama|chame");
  if (pedeTimerPalavra && cancela && !temDur) { r.tipo = Tipo::TIMER_CANCELAR; return true; }
  if (pedeTimerPalavra && !temDur && !temHor &&
      has(f, "quanto|quanto tempo|falta*|cade|status|como esta|ainda|resta*|sobrou")) {
    r.tipo = Tipo::TIMER_STATUS; return true;
  }
  if ((pedeTimerPalavra || pedeAcordar || has(f, "cronometro|cronometrar") ||
       ((pedeAvisar || has(f, "cronometra*|conta")) && !pedeLembrete)) && (temDur || temHor)) {
    r.tipo = Tipo::TIMER_NOVO;
    if (temDur) { r.seg = durSeg; marcarIntervalo(fora, dIni, dFim); marcarConectivos(f, fora, dIni); }
    else {
      r.seg = segAteHorario(ctx, hSeg, diasOff, r.semRelogio);
      marcarIntervalo(fora, hIni, hFim);
    }
    extrairRotulo(f, fora, r.texto, sizeof(r.texto), true);
    return true;
  }
  if (pedeTimerPalavra && !pedeLembrete) { r.tipo = Tipo::TIMER_NOVO; r.seg = 0; return true; }

  // ---------- lembrete novo ----------
  if (pedeLembrete && !has(f, "voce lembra|voce se lembra|lembra de mim")) {
    r.tipo = Tipo::LEMBRETE_NOVO;
    if (temDur) { r.seg = durSeg; marcarIntervalo(fora, dIni, dFim); marcarConectivos(f, fora, dIni); }
    else if (temHor || diasOff > 0) {
      long alvo = temHor ? hSeg : 9 * 3600L;
      r.seg = segAteHorario(ctx, alvo, diasOff, r.semRelogio);
      if (temHor) { marcarIntervalo(fora, hIni, hFim); marcarConectivos(f, fora, hIni); }
    }
    extrairRotulo(f, fora, r.texto, sizeof(r.texto));
    return true;
  }

  // ---------- controle do robô ----------
  if (has(f, "modo pet|vira pet|vire pet|modo fofo|fica fofa|olhinhos")) { r.tipo = Tipo::MODO_PET; return true; }
  if (has(f, "modo wheatley|modo whitley|modo wheatly|vira wheatley|vire wheatley|chama o wheatley")) { r.tipo = Tipo::MODO_WHEATLEY; return true; }
  if (has(f, "modo glados|modo normal|volta ao normal|modo sarcastico|volta glados")) { r.tipo = Tipo::MODO_GLADOS; return true; }
  if (has(f, "olha pra mim|olha para mim|olha aqui|olha pra ca|olhe pra mim")) { r.tipo = Tipo::OLHAR; r.a = 4; return true; }
  if (has(f, "olha|olhe|olhar|vira|vire|aponta|mira") && has(f, "esquerda|direita|cima|baixo|frente|centro|aqui|meio")) {
    r.tipo = Tipo::OLHAR;
    r.a = has(f, "esquerda") ? 0 : has(f, "direita") ? 1 : has(f, "cima") ? 2 : has(f, "baixo") ? 3 : 4;
    return true;
  }
  if (has(f, "pisca|piscar|pisque|piscadinha")) { r.tipo = Tipo::PISCAR; return true; }
  if (has(f, "brilho|escurece*|clareia*|tela mais|diminui a tela|aumenta a tela|ilumina*")) {
    r.tipo = Tipo::BRILHO;
    double v; int ni = proximoNumero(f, 0, v);
    if (ni >= 0) { r.a = (int)v; if (r.a > 100) r.a = 100; if (r.a < 1) r.a = 1; }
    else if (has(f, "maximo|maxima|total")) r.a = 100;
    else if (has(f, "minimo|minima")) r.a = 5;
    else r.b = has(f, "diminui*|diminua|menos|abaixa*|baixa*|escurece*|escurecer|reduz*") ? -1 : 1;
    return true;
  }
  if (has(f, "fique|fica|ficar|faz|faca|mostre|mostra|cara|expressao|poe|ponha|coloca") &&
      !has(f, "quieta|quieto|silencio|nao|nunca|para de|deixa de|deixe de")) {
    char nome[16];
    if (indiceEmocao(f, nome, sizeof(nome))) { r.tipo = Tipo::EXPRESSAO; copiar(r.texto, sizeof(r.texto), nome); return true; }
  }
  if (has(f, "concorda|diz que sim|diga que sim|balanca a cabeca|acena sim|faz sim")) { r.tipo = Tipo::GESTO; r.a = 0; return true; }
  if (has(f, "diz que nao|diga que nao|nega|discorda|faz nao|balanca nao")) { r.tipo = Tipo::GESTO; r.a = 1; return true; }

  // ---------- jogos e sorteios ----------
  if (has(f, "pedra") && (has(f, "papel|tesoura") || has(f, "jokenpo|jokempo|ppt"))) {
    r.tipo = Tipo::JOGO_PPT; r.a = -1;
    int p0 = pos(f, "pedra"), p1 = pos(f, "papel"), p2 = pos(f, "tesoura");
    int cont = (p0 >= 0) + (p1 >= 0) + (p2 >= 0);
    if (cont == 1 || !has(f, "papel tesoura|pedra papel")) {
      if (p0 >= 0 && cont == 1) r.a = 0; else if (p1 >= 0 && cont == 1) r.a = 1; else if (p2 >= 0 && cont == 1) r.a = 2;
    }
    return true;
  }
  if (has(f, "jokenpo|jokempo|ppt")) {
    r.tipo = Tipo::JOGO_PPT; r.a = has(f, "pedra") ? 0 : has(f, "papel") ? 1 : has(f, "tesoura") ? 2 : -1; return true;
  }
  if (has(f, "pedra|papel|tesoura") && has(f, "jogo|joga|jogar|jogue|escolho|vou de|vou jogar|minha jogada")) {
    r.tipo = Tipo::JOGO_PPT; r.a = has(f, "pedra") ? 0 : has(f, "papel") ? 1 : 2; return true;
  }
  if (has(f, "par ou impar|parimpar|par impar|impar ou par")) {
    r.tipo = Tipo::JOGO_PARIMPAR; r.a = -1; r.b = -1;
    F g; g.n = 0;
    for (int i = 0; i < f.n && g.n < kTok; i++) {
      if (!strcmp(f.tok[i], "par") && i + 2 < f.n + 1 && i + 1 < f.n && !strcmp(f.tok[i + 1], "ou")) { i += 2; continue; }
      if (!strcmp(f.tok[i], "impar") && i + 1 < f.n && !strcmp(f.tok[i + 1], "ou")) { i += 2; continue; }
      if ((!strcmp(f.tok[i], "ou") && i > 0 && (!strcmp(f.tok[i - 1], "par") || !strcmp(f.tok[i - 1], "impar")))) continue;
      copiar(g.tok[g.n++], kTokLen, f.tok[i]);
    }
    if (has(g, "impar|impares")) r.a = 1;
    else if (has(g, "par|pares")) r.a = 0;
    double v; if (proximoNumero(g, 0, v) >= 0) r.b = (int)v;
    return true;
  }
  if (has(f, "cara ou coroa|cara coroa|joga uma moeda|jogue uma moeda|lanca uma moeda|moeda")) { r.tipo = Tipo::CARA_COROA; return true; }
  {
    int pd = pos(f, "d");
    double dv = 0;
    bool dN = pd >= 0 && pd + 1 < f.n && ehNumero(f.tok[pd + 1], dv);
    if (has(f, "dado*") || (dN && dv >= 2 && dv <= 1000)) {
      r.tipo = Tipo::JOGO_DADO; r.a = 6;
      double v;
      if (dN && dv >= 2 && dv <= 1000) r.a = (int)dv;
      else {
        for (int k = 0; k + 1 < f.n; k++)
          if (ehNumero(f.tok[k], v) && palavraCasa(f.tok[k + 1], "lado*") | palavraCasa(f.tok[k + 1], "face*")) { if (v >= 2 && v <= 1000) r.a = (int)v; }
        if (r.a == 6) { int ni = proximoNumero(f, 0, v); if (ni >= 0 && v >= 2 && v <= 1000 && has(f, "dado de|dado com")) r.a = (int)v; }
      }
      return true;
    }
  }
  if ((has(f, "sorteie|sorteia|sortear|sorteio|numero aleatorio|numero random|aleatorio") ||
       (has(f, "escolh*|gera|gere|diz|fala|da|pensa|pense|escreve") && has(f, "numero"))) && !has(f, "senha")) {
    double v1, v2;
    int i1 = proximoNumero(f, 0, v1);
    if (i1 >= 0 || (!has(f, "ou") && !has(f, "entre"))) {
      r.tipo = Tipo::SORTEIO; r.a = 1; r.b = 100;
      if (i1 >= 0) {
        int i2 = proximoNumero(f, i1 + 1, v2);
        if (i2 >= 0) { r.a = (int)v1; r.b = (int)v2; }
        else { r.a = 1; r.b = (int)v1; }
        if (r.a > r.b) { int t = r.a; r.a = r.b; r.b = t; }
      }
      return true;
    }
  }
  if (has(f, "escolh*|decide|decida|sorteie entre|sorteia entre|qual voce prefere") ||
      (has(f, "ou") && has(f, "qual|melhor|prefere|devo|vale")) ) {
    // opções: depois de "entre" / "escolha" / "decida", separadas por "ou", "e" ou vírgula
    int ini = 0;
    int pe = pos(f, "entre");
    int pc = pos(f, "escolh*|decide|decida|prefere|devo|vale");
    if (pe >= 0) ini = pe + 1; else if (pc >= 0) ini = pc + 1;
    char opcoes[96] = {0}; size_t o = 0; char atual[40] = {0}; size_t al = 0;
    auto fecha = [&]() {
      while (al > 0 && atual[al - 1] == ' ') al--;
      atual[al] = 0;
      if (al > 0 && o + al + 2 < sizeof(opcoes)) { if (o) opcoes[o++] = '|'; memcpy(opcoes + o, atual, al); o += al; opcoes[o] = 0; }
      al = 0; atual[0] = 0;
    };
    int nOpc = 0;
    for (int i = ini; i < f.n; i++) {
      const char* t = f.tok[i];
      if (!strcmp(t, "ou") || !strcmp(t, "e")) { if (al) { fecha(); nOpc++; } continue; }
      if (nOpc >= 1 && (!strcmp(t, "qual") || !strcmp(t, "quem") || !strcmp(t, "voce") || !strcmp(t, "devo") || !strcmp(t, "melhor") ||
                        !strcmp(t, "prefere") || !strcmp(t, "vale") || !strcmp(t, "porque"))) break;
      if (al == 0 && (!strcmp(t, "o") || !strcmp(t, "a") || !strcmp(t, "um") || !strcmp(t, "uma") || !strcmp(t, "1") || !strcmp(t, "para") ||
                      !strcmp(t, "voce") || !strcmp(t, "qual") || !strcmp(t, "entre") || !strcmp(t, "que"))) continue;
      size_t l = strlen(t);
      if (al + l + 2 < sizeof(atual)) { if (al) atual[al++] = ' '; memcpy(atual + al, t, l); al += l; atual[al] = 0; }
    }
    if (al) { fecha(); nOpc++; }
    if (nOpc >= 2) { r.tipo = Tipo::ESCOLHER; copiar(r.texto, sizeof(r.texto), opcoes); r.a = nOpc; return true; }
  }
  if (has(f, "senha|password") && has(f, "aleatoria|gera*|gere|cria*|crie|forte|segura|nova|aleatorio|me da|sugere*")) {
    r.tipo = Tipo::SENHA; r.a = 16;
    double v; if (proximoNumero(f, 0, v) >= 0 && v >= 6 && v <= 64) r.a = (int)v;
    return true;
  }

  // ---------- conversões e contas ----------
  if (conversao(f, r)) return true;
  if (diasAte(f, r)) { r.tipo = Tipo::DIAS_ATE; return true; }
  {
    bool verbo = has(f, "quanto|quantos|calcul*|resolv*|resultado|conta|faz a conta|me diz");
    bool soExpr = true;
    int numeros = 0;
    for (int i = 0; i < f.n; i++) {
      double v;
      bool opw = !strcmp(f.tok[i], "mais") || !strcmp(f.tok[i], "menos") || !strcmp(f.tok[i], "vezes") || !strcmp(f.tok[i], "x") ||
                 !strcmp(f.tok[i], "dividido") || !strcmp(f.tok[i], "por") || !strcmp(f.tok[i], "cento") || !strcmp(f.tok[i], "elevado") ||
                 !strcmp(f.tok[i], "a") || !strcmp(f.tok[i], "ao") || !strcmp(f.tok[i], "quadrado") || !strcmp(f.tok[i], "cubo") ||
                 !strcmp(f.tok[i], "raiz") || !strcmp(f.tok[i], "quadrada") || !strcmp(f.tok[i], "de") || !strcmp(f.tok[i], "multiplicado") ||
                 !strcmp(f.tok[i], "metade") || !strcmp(f.tok[i], "dobro") || !strcmp(f.tok[i], "triplo") || !strcmp(f.tok[i], "sobre");
      bool cru = false;
      for (const char* p = f.tok[i]; *p; p++) if (strchr("+-*/^%()", *p)) cru = true;
      if (ehNumero(f.tok[i], v) || (cru && (isDig(f.tok[i][0]) || f.tok[i][0] == '('))) numeros++;
      else if (!opw && !cru) soExpr = false;
    }
    bool temOpPalavra = has(f, "mais|menos|vezes|dividido|multiplicado|elevado|quadrado|cubo|raiz|por cento|metade|dobro|triplo");
    bool temOpSimbolo = false, soBarra = true;
    for (int i = 0; i < f.n; i++) for (const char* p = f.tok[i]; *p; p++) {
      if (strchr("+*^%-", *p)) { temOpSimbolo = true; soBarra = false; }
      else if (*p == '/') temOpSimbolo = true;
    }
    if (!verbo && soBarra && !temOpPalavra) temOpSimbolo = false;  // "25/12" sozinho é data, não conta
    bool temX = false;
    for (int i = 1; i + 1 < f.n; i++) { double a, b; if (!strcmp(f.tok[i], "x") && ehNumero(f.tok[i - 1], a) && ehNumero(f.tok[i + 1], b)) temX = true; }
    if ((verbo || soExpr) && numeros >= 1 && (temOpPalavra || temOpSimbolo || temX)) {
      char conta[160]; double out;
      if (montarConta(f, conta, sizeof(conta), out)) {
        r.tipo = Tipo::CALCULO; r.n1 = out; copiar(r.texto, sizeof(r.texto), conta);
        return true;
      }
      if (verbo) { r.tipo = Tipo::CALCULO; r.n1 = NAN; copiar(r.texto, sizeof(r.texto), conta); return true; }
    }
  }

  // ---------- data, hora, clima ----------
  bool diaSemanaPalavra = false;
  for (int d = 0; d < 7; d++) { char sp[32]; snprintf(sp, sizeof(sp), "%s*", kDiasSemana[d]); if (has(f, sp)) diaSemanaPalavra = true; }
  if ((has(f, "que dia|qual dia|qual a data|data de hoje|data hoje|dia do mes|em que dia|dia de hoje|dia da semana|que mes|que ano|em que mes|em que ano|qual e a data|hoje e que dia|dia e hoje|a data") &&
       has(f, "hoje|amanha|ontem|data|semana|mes|ano|estamos|daqui a|depois de amanha|sera|foi")) ||
      (has(f, "data") && !has(f, "dados")) || (diaSemanaPalavra && has(f, "hoje|amanha|ontem") && !has(f, "falta*|faltam"))) {
    r.tipo = Tipo::DATA; r.a = 0;
    if (has(f, "depois de amanha")) r.a = 2;
    else if (has(f, "amanha")) r.a = 1;
    else if (has(f, "ontem")) r.a = -1;
    else if (has(f, "daqui a|daqui")) { double v; if (proximoNumero(f, 0, v) >= 0 && has(f, "dia|dias")) r.a = (int)v; }
    return true;
  }
  if (f.n <= 2 && has(f, "hora|horas|horario")) { r.tipo = Tipo::HORA; return true; }
  if (!has(f, "em|no|na|nos") && has(f, "que horas|horas sao|que hora|hora agora|hora atual|hora certa|sabe as horas|diz a hora|diga a hora|qual a hora|qual e a hora|me diz as horas|horas") &&
      !temDur) { r.tipo = Tipo::HORA; return true; }
  if (has(f, "clima|previsao|vai chover|temperatura|chovendo|esta frio|esta quente|esta calor|como esta o tempo|tempo la fora|tempo hoje|que tempo|chuva|tempo agora|esta chovendo|vai fazer sol|quantos graus tem|graus la fora|faz quantos graus|esta quantos graus|esta fazendo calor|esta fazendo frio")) {
    r.tipo = Tipo::CLIMA; return true;
  }

  // ---------- nome e memória ----------
  if (has(f, "qual e meu nome|qual meu nome|como eu me chamo|sabe meu nome|lembra meu nome|quem sou eu|meu nome qual|lembra do meu nome|sabe o meu nome|sabe qual e meu nome")) { r.tipo = Tipo::NOME_PERGUNTAR; return true; }
  if (f.n >= 3 && ((!strcmp(f.tok[0], "meu") && !strcmp(f.tok[1], "nome") && (!strcmp(f.tok[2], "e") || !strcmp(f.tok[2], "eh"))) ||
                   (!strcmp(f.tok[0], "me") && !strcmp(f.tok[1], "chamo")) ||
                   (f.n >= 4 && !strcmp(f.tok[0], "pode") && !strcmp(f.tok[1], "me") && !strcmp(f.tok[2], "chamar")))) {
    int ini = !strcmp(f.tok[0], "meu") ? 3 : (!strcmp(f.tok[0], "me") ? 2 : 3);
    if (ini < f.n && !strcmp(f.tok[ini], "de")) ini++;
    if (ini < f.n) { r.tipo = Tipo::NOME_DEFINIR; copiar(r.texto, sizeof(r.texto), f.tok[ini]); return true; }
  }
  if (has(f, "o que voce sabe sobre mim|o que voce sabe de mim|o que sabe sobre mim|o que voce lembra de mim|o que voce sabe a meu respeito")) { r.tipo = Tipo::O_QUE_SABE; return true; }
  if (has(f, "esquece|esqueca|esquecer|apaga da memoria|apague da memoria") && f.n >= 2) {
    int p = pos(f, "esquece|esqueca|esquecer|apaga|apague");
    int ini = p + 1;
    while (ini < f.n && (!strcmp(f.tok[ini], "que") || !strcmp(f.tok[ini], "o") || !strcmp(f.tok[ini], "a") || !strcmp(f.tok[ini], "meu") ||
                         !strcmp(f.tok[ini], "minha") || !strcmp(f.tok[ini], "da") || !strcmp(f.tok[ini], "memoria") || !strcmp(f.tok[ini], "de"))) ini++;
    if (ini < f.n) { r.tipo = Tipo::ESQUECER; juntar(f, nullptr, ini, r.texto, sizeof(r.texto)); return true; }
  }
  if (f.n >= 3 && (!strcmp(f.tok[0], "qual") || !strcmp(f.tok[0], "quais") || !strcmp(f.tok[0], "como"))) {
    for (int k = 1; k <= 3 && k + 1 < f.n; k++) {
      if (!strcmp(f.tok[k], "meu") || !strcmp(f.tok[k], "minha") || !strcmp(f.tok[k], "meus") || !strcmp(f.tok[k], "minhas")) {
        if (!strcmp(f.tok[k + 1], "nome")) { r.tipo = Tipo::NOME_PERGUNTAR; return true; }
        r.tipo = Tipo::MEMORIA_PERGUNTAR; juntar(f, nullptr, k + 1, r.texto, sizeof(r.texto)); return true;
      }
    }
  }

  // ---------- conversa ----------
  if (has(f, "o que voce sabe fazer|o que voce faz|o que voce pode|o que voce consegue|como te uso|como usar|como funciona voce|o que posso pedir|quais comandos|quais sao os comandos") ||
      (f.n <= 3 && has(f, "ajuda|help|comandos|menu|socorro"))) { r.tipo = Tipo::AJUDA; return true; }
  if (has(f, "quem e voce|quem voce e|como voce se chama|qual seu nome|qual e seu nome|se apresente|se apresenta|o que voce e|quem e voce mesmo|quem e vc")) { r.tipo = Tipo::QUEM_VOCE; return true; }
  if (has(f, "voce gosta de mim|gosta de mim|voce me ama|voce me odeia|somos amigos|voce e minha amiga")) { r.tipo = Tipo::AFINIDADE; return true; }
  if (has(f, "como voce esta|como voce vai|como voce se sente|tudo bem com voce|voce esta bem|como esta voce|como vai voce|tudo bem|como vai|tudo certo|como esta") &&
      !has(f, "tempo|clima|timer|pomodoro")) { r.tipo = Tipo::COMO_ESTA; return true; }
  if (has(f, "piada|me faz rir|algo engracado|me alegra|me faz rir|conta algo engracado|humor|trocadilho")) { r.tipo = Tipo::PIADA; return true; }
  if (has(f, "curiosidade*|fato curioso|voce sabia|me conta algo|me ensina algo|sabia que|fato aleatorio|me surpreende|algo interessante")) { r.tipo = Tipo::CURIOSIDADE; return true; }
  if (has(f, "bolo|cake")) { r.tipo = Tipo::BOLO; return true; }
  if (has(f, "obrigad*|valeu|agradeco|thanks|agradecido|muito obrigad*")) { r.tipo = Tipo::OBRIGADO; return true; }
  if (has(f, "te amo|voce e otima|voce e incrivel|voce e inteligente|voce e legal|voce e demais|voce e a melhor|voce e perfeita|voce e linda|voce e genial|amo voce|gosto de voce|voce arrasa|voce manda bem|parabens|voce e top|muito bom|bom trabalho|mandou bem")) { r.tipo = Tipo::ELOGIO; return true; }
  if (has(f, "voce e burra|voce e chata|voce e inutil|voce e lenta|voce e feia|voce e idiota|cale a boca|cala a boca|odeio voce|te odeio|voce e horrivel|voce e ruim|voce e estupida|voce e besta|voce nao serve|voce e um lixo|voce e uma droga|voce e irritante")) { r.tipo = Tipo::INSULTO; return true; }
  if (has(f, "tchau|ate mais|ate logo|ate amanha|ate breve|adeus|vou dormir|vou embora|fui|vou sair|ate a proxima|vou nessa|boa noite e tchau|vou deitar")) { r.tipo = Tipo::DESPEDIDA; return true; }
  if (has(f, "bom dia|boa tarde|boa noite")) {
    r.tipo = Tipo::SAUDACAO; r.a = has(f, "bom dia") ? 1 : has(f, "boa tarde") ? 2 : 3; return true;
  }
  if (has(f, "oi|e ai|ei|hey|salve|fala|alo|eae|oi glados|ola glados|e ai glados") && f.n <= 4) { r.tipo = Tipo::SAUDACAO; r.a = 0; return true; }
  if (f.n >= 2 && (!strcmp(f.tok[0], "oi") || !strcmp(f.tok[0], "ei") || !strcmp(f.tok[0], "hey")) && has(f, "glados")) {
    r.tipo = Tipo::SAUDACAO; r.a = 0; return true;
  }

  return false;
}

// ======================================================================
// Auxiliares públicos
// ======================================================================

void normalizar(const char* in, char* out, size_t cap) {
  F f; preparar(in, f);
  juntar(f, nullptr, 0, out, cap);
}

const char* nomeUnidade(int u) { return (u >= 0 && u < kNUn) ? kUn[u].nome : ""; }

const char* nomeTipo(Tipo t) {
  static const char* nomes[] = {
    "NENHUM", "HORA", "DATA", "DIAS_ATE", "TIMER_NOVO", "TIMER_STATUS", "TIMER_CANCELAR", "LEMBRETE_NOVO",
    "LEMBRETES_LISTAR", "LEMBRETES_LIMPAR", "CRONOMETRO_INICIAR", "CRONOMETRO_PARAR", "POMODORO_INICIAR",
    "POMODORO_PARAR", "POMODORO_STATUS", "REUNIAO_INICIAR", "REUNIAO_FIM", "CALCULO", "CONVERSAO", "SORTEIO",
    "ESCOLHER", "SENHA", "JOGO_DADO", "JOGO_PPT", "JOGO_PARIMPAR", "CARA_COROA", "CLIMA", "NOME_DEFINIR",
    "NOME_PERGUNTAR", "APRENDER", "MEMORIA_PERGUNTAR", "ESQUECER", "O_QUE_SABE", "MODO_PET", "MODO_WHEATLEY", "MODO_GLADOS",
    "OLHAR", "PISCAR", "EXPRESSAO", "BRILHO", "GESTO", "SAUDACAO", "DESPEDIDA", "OBRIGADO", "ELOGIO", "INSULTO",
    "QUEM_VOCE", "AJUDA", "COMO_ESTA", "AFINIDADE", "PIADA", "CURIOSIDADE", "BOLO"};
  int i = (int)t;
  return (i >= 0 && i < (int)(sizeof(nomes) / sizeof(nomes[0]))) ? nomes[i] : "?";
}

}  // namespace nlu
