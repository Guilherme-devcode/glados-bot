// icons.cpp — desenho dos ícones: dialeto comum + texto 3x5 + registro.
#include "icons.h"
#include <math.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include "icons_font.h"

namespace {

// ---- contexto de desenho ----
Adafruit_SSD1306* D = nullptr;
float CX = 64, CY = 32, S = 1, ZOOM = 1;
bool ROT = false;
float CA = 1, SA = 0, RPX = 0, RPY = 0;
float CLK = -1;
float CLK_OVERRIDE = -2;
float VOZ = 0;
const uint16_t WH = SSD1306_WHITE, BK = SSD1306_BLACK;
const float PIF = 3.14159265f;

inline int R_(float v) { return (int)floorf(v + 0.5f); }  // igual ao Math.round do JS
inline int imin(int a, int b) { return a < b ? a : b; }
inline int imax(int a, int b) { return a > b ? a : b; }

void P(float x, float y, int& ox, int& oy) {
  if (ROT) {
    float dx = x - RPX, dy = y - RPY;
    float rx = dx * CA - dy * SA + RPX, ry = dx * SA + dy * CA + RPY;
    x = rx; y = ry;
  }
  ox = R_(CX + x * S * ZOOM);
  oy = R_(CY + y * S * ZOOM);
}

void triPx(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) {
  int minx = imax(0, imin(x0, imin(x1, x2))), maxx = imin(127, imax(x0, imax(x1, x2)));
  int miny = imax(0, imin(y0, imin(y1, y2))), maxy = imin(63, imax(y0, imax(y1, y2)));
  for (int y = miny; y <= maxy; y++) {
    for (int x = minx; x <= maxx; x++) {
      long w0 = (long)(x1 - x0) * (y - y0) - (long)(y1 - y0) * (x - x0);
      long w1 = (long)(x2 - x1) * (y - y1) - (long)(y2 - y1) * (x - x1);
      long w2 = (long)(x0 - x2) * (y - y2) - (long)(y0 - y2) * (x - x2);
      if ((w0 >= 0 && w1 >= 0 && w2 >= 0) || (w0 <= 0 && w1 <= 0 && w2 <= 0)) D->drawPixel(x, y, c);
    }
  }
}

void fillRectPx(int x, int y, int w, int h, uint16_t c) {
  for (int j = 0; j < h; j++) D->drawFastHLine(x, y + j, w, c);
}

// ---- texto 3x5 ----
void drawText(int px, int py, const char* s, int m, uint16_t c, int maxChars) {
  for (int i = 0; s[i] && i < maxChars; i++) {
    uint8_t ch = (uint8_t)s[i];
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    if (ch < 32 || ch > 90) ch = 32;
    const uint8_t* g = G_FONT[ch - 32];
    for (int row = 0; row < 5; row++)
      for (int col = 0; col < 3; col++)
        if ((g[row] >> (2 - col)) & 1) fillRectPx(px + (i * 4 + col) * m, py + row * m, m, m, c);
  }
}

// ---- operações do dialeto ----
void fcc(float x, float y, float r, uint16_t c) { int ox, oy; P(x, y, ox, oy); D->fillCircle(ox, oy, imax(1, R_(r * S * ZOOM)), c); }
void fc(float x, float y, float r) { fcc(x, y, r, WH); }
void kc(float x, float y, float r) { fcc(x, y, r, BK); }
void dc(float x, float y, float r) { int ox, oy; P(x, y, ox, oy); D->drawCircle(ox, oy, imax(1, R_(r * S * ZOOM)), WH); }

void frc(float x, float y, float w, float h, uint16_t c) {
  if (!ROT) {
    int x0 = R_(CX + x * S * ZOOM), y0 = R_(CY + y * S * ZOOM);
    int x1 = R_(CX + (x + w) * S * ZOOM), y1 = R_(CY + (y + h) * S * ZOOM);
    fillRectPx(x0, y0, imax(1, x1 - x0), imax(1, y1 - y0), c);
  } else {
    int ax, ay, bx, by, cx, cy, dx, dy;
    P(x, y, ax, ay); P(x + w, y, bx, by); P(x + w, y + h, cx, cy); P(x, y + h, dx, dy);
    triPx(ax, ay, bx, by, cx, cy, c); triPx(ax, ay, cx, cy, dx, dy, c);
  }
}
void fr(float x, float y, float w, float h) { frc(x, y, w, h, WH); }
void kr(float x, float y, float w, float h) { frc(x, y, w, h, BK); }

void lnc(float x0, float y0, float x1, float y1, uint16_t c, bool thick) {
  int ax, ay, bx, by; P(x0, y0, ax, ay); P(x1, y1, bx, by);
  D->drawLine(ax, ay, bx, by, c);
  if (thick) { D->drawLine(ax + 1, ay, bx + 1, by, c); D->drawLine(ax, ay + 1, bx, by + 1, c); D->drawLine(ax + 1, ay + 1, bx + 1, by + 1, c); }
}
void ln(float a, float b, float c, float d) { lnc(a, b, c, d, WH, false); }
void kl(float a, float b, float c, float d) { lnc(a, b, c, d, BK, false); }
void tl(float a, float b, float c, float d) { lnc(a, b, c, d, WH, true); }
void tk(float a, float b, float c, float d) { lnc(a, b, c, d, BK, true); }

void dr(float x, float y, float w, float h) {
  if (!ROT) {
    int x0 = R_(CX + x * S * ZOOM), y0 = R_(CY + y * S * ZOOM);
    int x1 = R_(CX + (x + w) * S * ZOOM), y1 = R_(CY + (y + h) * S * ZOOM);
    int ww = imax(1, x1 - x0), hh = imax(1, y1 - y0);
    D->drawFastHLine(x0, y0, ww, WH); D->drawFastHLine(x0, y0 + hh - 1, ww, WH);
    D->drawFastVLine(x0, y0, hh, WH); D->drawFastVLine(x0 + ww - 1, y0, hh, WH);
  } else {
    ln(x, y, x + w, y); ln(x + w, y, x + w, y + h); ln(x + w, y + h, x, y + h); ln(x, y + h, x, y);
  }
}
void ftc(float x0, float y0, float x1, float y1, float x2, float y2, uint16_t c) {
  int a, b, cc, d, e, f; P(x0, y0, a, b); P(x1, y1, cc, d); P(x2, y2, e, f); triPx(a, b, cc, d, e, f, c);
}
void ft(float a, float b, float c, float d, float e, float f) { ftc(a, b, c, d, e, f, WH); }
void kt(float a, float b, float c, float d, float e, float f) { ftc(a, b, c, d, e, f, BK); }
void dp(float x, float y) { int ox, oy; P(x, y, ox, oy); D->drawPixel(ox, oy, WH); }
void txc(float x, float y, const char* s, float sc, uint16_t c) {
  int ox, oy; P(x, y, ox, oy); drawText(ox, oy, s, imax(1, R_(sc * S * ZOOM)), c, 1000);
}
void tx(float x, float y, const char* s, float sc) { txc(x, y, s, sc, WH); }
void kx(float x, float y, const char* s, float sc) { txc(x, y, s, sc, BK); }
void rt(float ang, float px, float py) {
  if (ang == 0.0f) { ROT = false; return; }
  ROT = true; CA = cosf(ang); SA = sinf(ang); RPX = px; RPY = py;
}
void zm(float f) { ZOOM = f; }

// ---- ajudantes ----
inline float clamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
inline float lerp(float a, float b, float u) { return a + (b - a) * u; }
inline float ease(float u) { return u * u * (3.0f - 2.0f * u); }
inline float ph(float t, float a, float b) { return clamp01((t - a) / (b - a)); }
inline float spring(float u) { return u >= 1.0f ? 1.0f : 1.0f - expf(-7.0f * u) * cosf(11.0f * u); }
inline float rnd01(int i) { uint32_t x = (uint32_t)i * 1103515245u + 12345u; x = (x >> 16) & 0x7fff; return x / 32768.0f; }
inline float fract(float x) { return x - floorf(x); }
inline float clk() { return CLK; }
inline float voz() { return VOZ; }

#include "icons_data.h"

}  // namespace

namespace icons {

int count() { return G_ICONS_N; }
const char* name(int id) { return (id >= 0 && id < G_ICONS_N) ? G_ICONS[id].nome : ""; }
unsigned defaultMs(int id) { return (id >= 0 && id < G_ICONS_N) ? G_ICONS[id].ms : 3000; }

int find(const char* q) {
  if (!q || !*q) return -1;
  char b[40]; int n = 0;
  for (; q[n] && n < 39; n++) b[n] = (q[n] >= 'A' && q[n] <= 'Z') ? q[n] + 32 : q[n];
  b[n] = 0;
  for (int i = 0; i < G_ICONS_N; i++) {
    if (!strcmp(G_ICONS[i].nome, b)) return i;
    const char* a = G_ICONS[i].apelidos;
    while (*a) {
      const char* e = strchr(a, ',');
      int len = e ? (int)(e - a) : (int)strlen(a);
      if (len == n && !strncmp(a, b, len)) return i;
      if (!e) break;
      a = e + 1;
    }
  }
  return -1;
}

void setVoz(float v) { VOZ = clamp01(v); }
void setClock(float secs) { CLK = secs; }
void setClockOverride(float secs) { CLK_OVERRIDE = secs; }
float clockNow() {
  if (CLK_OVERRIDE > -2) return CLK_OVERRIDE;
  time_t t = time(nullptr);
  if (t < 1700000000L) return -1;
  struct tm tmv; localtime_r(&t, &tmv);
  return tmv.tm_hour * 3600.0f + tmv.tm_min * 60.0f + tmv.tm_sec;
}

void draw(Adafruit_SSD1306* d, int id, float t, float cx, float cy, float s) {
  if (id < 0 || id >= G_ICONS_N) return;
  D = d; CX = cx; CY = cy; S = s; ZOOM = 1; ROT = false; CLK = clockNow();
  G_ICONS[id].draw(t);
  ROT = false; ZOOM = 1;
}

// UTF-8 -> ASCII maiúsculo; descarta o que a fonte não tem.
void sanitize(const char* in, char* out, int cap) {
  int o = 0;
  for (int i = 0; in[i] && o < cap - 1; i++) {
    uint8_t c = (uint8_t)in[i];
    if (c == 0xC3 && in[i + 1]) {
      uint8_t d = (uint8_t)in[++i]; char m = 0;
      if ((d >= 0xA0 && d <= 0xA3) || (d >= 0x80 && d <= 0x83)) m = 'A';
      else if (d == 0xA7 || d == 0x87) m = 'C';
      else if ((d >= 0xA8 && d <= 0xAA) || (d >= 0x88 && d <= 0x8A)) m = 'E';
      else if (d == 0xAD || d == 0x8D) m = 'I';
      else if ((d >= 0xB2 && d <= 0xB5) || (d >= 0x92 && d <= 0x95)) m = 'O';
      else if (d == 0xBA || d == 0x9A) m = 'U';
      if (m) out[o++] = m;
      continue;
    }
    if (c >= 0x80) { if (c >= 0xC0) { while (((uint8_t)in[i + 1] & 0xC0) == 0x80) i++; } continue; }
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c == '\n' || c == '\t') c = ' ';
    if (c < 32 || c > 90) continue;
    if (c == ' ' && (o == 0 || out[o - 1] == ' ')) continue;
    out[o++] = (char)c;
  }
  while (o > 0 && out[o - 1] == ' ') o--;
  out[o] = 0;
}

int labelLen(const char* text) { return (int)strlen(text); }

void drawLabel(Adafruit_SSD1306* d, const char* text, int nchars, int x0, int x1, int yc) {
  D = d;
  int len = (int)strlen(text);
  int w = x1 - x0;
  if (len <= 7) {
    int px = x0 + (w - (len * 8 - 2)) / 2;
    drawText(px, yc - 5, text, 2, WH, nchars);
    return;
  }
  const int maxc = w / 4;      // caracteres por linha
  char lines[6][20]; int nl = 0, ll = 0;
  lines[0][0] = 0;
  int i = 0;
  while (text[i] && nl < 5) {
    int ws = i; while (text[i] && text[i] != ' ') i++;
    int wl = i - ws;
    while (wl > 0) {
      int take = wl > maxc ? maxc : wl;
      if (ll > 0 && ll + 1 + take > maxc) { lines[nl][ll] = 0; if (++nl >= 5) break; ll = 0; lines[nl][0] = 0; }
      if (ll > 0) lines[nl][ll++] = ' ';
      for (int k = 0; k < take; k++) lines[nl][ll++] = text[ws + k];
      lines[nl][ll] = 0;
      ws += take; wl -= take;
      if (wl > 0) { if (++nl >= 5) break; ll = 0; lines[nl][0] = 0; }
    }
    while (text[i] == ' ') i++;
  }
  int total = (ll > 0 || nl == 0) ? nl + 1 : nl;
  if (total > 5) total = 5;
  int h = total * 7 - 2;
  int y = yc - h / 2;
  int left = nchars;
  for (int k = 0; k < total && left > 0; k++) {
    int n = (int)strlen(lines[k]);
    drawText(x0, y + k * 7, lines[k], 1, WH, left);
    left -= n + 1;
  }
}

}  // namespace icons
