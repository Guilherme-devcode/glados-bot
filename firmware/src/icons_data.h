#pragma once
// icons_data.h — GERADO por tools/gen_icons.py a partir de data/icons.txt.
// NÃO edite à mão. Incluído só por icons.cpp, depois de icons.h.

static void ic_trofeu(float t) {
  float b = fabsf(sinf(t * 4.0f)) * 1.5f;
  float u = ph(t, 0.0f, 1.1f);
  if (u < 1.0f) {
    for (int i = 0; i < 16; i++) {
      float a = rnd01(i) * 6.2832f;
      float sp = 16.0f + rnd01(i + 20) * 18.0f;
      fr(cosf(a) * sp * u * 1.3f, sinf(a) * sp * u * 0.9f + 18.0f * u * u - 6.0f, 2.0f, 2.0f);
    }
  }
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.5f)));
  float y0 = -b;
  dc(-14.0f, -11.0f + y0, 5.0f);
  dc(14.0f, -11.0f + y0, 5.0f);
  ft(-11.0f, -18.0f + y0, 11.0f, -18.0f + y0, 4.0f, 4.0f + y0);
  ft(-11.0f, -18.0f + y0, -4.0f, 4.0f + y0, 4.0f, 4.0f + y0);
  fr(-2.0f, 4.0f + y0, 4.0f, 8.0f);
  fr(-9.0f, 12.0f, 18.0f, 4.0f);
  fr(-12.0f, 16.0f, 24.0f, 3.0f);
  kc(-4.0f, -12.0f + y0, 1.5f);
  zm(1.0f);
  for (int i = 0; i < 6; i++) {
    float a = i * 1.05f + rnd01(i) * 0.5f;
    float rr = 21.0f + rnd01(i + 9) * 5.0f;
    float sx = cosf(a) * rr;
    float sy = sinf(a) * rr * 0.9f - 4.0f;
    float z = sinf(PIF * fract(t * 1.2f + rnd01(i + 3))) * 3.0f;
    ln(sx - z, sy, sx + z, sy);
    ln(sx, sy - z, sx, sy + z);
  }
}

static void ic_agenda(float t) {
  float pop = spring(ph(t, 0.0f, 0.5f));
  zm(0.8f + 0.2f * pop);
  dr(-20.0f, -14.0f, 40.0f, 34.0f);
  fr(-20.0f, -14.0f, 40.0f, 9.0f);
  fr(-12.0f, -19.0f, 3.0f, 9.0f);
  fr(9.0f, -19.0f, 3.0f, 9.0f);
  for (int r = 0; r < 3; r++) {
    for (int c = 0; c < 5; c++) {
      fr(-15.0f + c * 7.0f, -1.0f + r * 7.0f, 3.0f, 3.0f);
    }
  }
  float hl = 0.5f + 0.5f * sinf(t * 7.0f);
  kr(5.0f, 5.0f, 9.0f, 9.0f);
  fr(6.0f, 6.0f, 7.0f, 7.0f);
  if (hl > 0.5f) kr(8.0f, 8.0f, 3.0f, 3.0f);
  float bd = 11.0f * spring(ph(t, 0.55f, 0.95f));
  if (bd > 1.0f) {
    fc(13.0f, 11.0f, bd + 1.5f);
    kc(13.0f, 11.0f, bd - 0.5f);
    fc(13.0f, 11.0f, bd - 2.0f);
    float u = ph(t, 0.95f, 1.5f);
    float p1 = clamp01(u * 2.0f);
    float p2 = clamp01(u * 2.0f - 1.0f);
    tk(8.0f, 11.0f, lerp(8.0f, 11.5f, p1), lerp(11.0f, 14.5f, p1));
    if (p2 > 0.0f) tk(11.5f, 14.5f, lerp(11.5f, 18.0f, p2), lerp(14.5f, 7.5f, p2));
  }
}

static void ic_pr(float t) {
  float a = spring(ph(t, 0.0f, 0.5f));
  zm(0.8f + 0.2f * a);
  tl(-14.0f, -9.0f, -14.0f, 9.0f);
  tl(14.0f, 9.0f, 14.0f, -12.0f);
  tl(14.0f, -12.0f, 3.0f, -12.0f);
  ft(0.0f, -12.0f, 7.0f, -18.0f, 7.0f, -6.0f);
  fc(-14.0f, -14.0f, 6.0f);
  kc(-14.0f, -14.0f, 3.0f);
  fc(-14.0f, 14.0f, 6.0f);
  kc(-14.0f, 14.0f, 3.0f);
  fc(14.0f, 14.0f, 6.0f);
  kc(14.0f, 14.0f, 3.0f);
  float u = fract(t * 0.8f);
  float px = 14.0f;
  float py = 14.0f;
  if (u < 0.5f) {
    py = lerp(14.0f, -12.0f, u * 2.0f);
  } else {
    px = lerp(14.0f, 0.0f, (u - 0.5f) * 2.0f);
    py = -12.0f;
  }
  fc(px, py, 3.0f);
  float rr = 8.0f + 14.0f * fract(t * 1.1f);
  if (fract(t * 1.1f) < 0.6f) dc(-14.0f, -14.0f, rr);
}

static void ic_merge(float t) {
  float a = spring(ph(t, 0.0f, 0.5f));
  zm(0.8f + 0.2f * a);
  tl(-16.0f, -14.0f, 8.0f, -2.0f);
  tl(-16.0f, 14.0f, 8.0f, 2.0f);
  fc(-16.0f, -14.0f, 5.0f);
  fc(-16.0f, 14.0f, 5.0f);
  float u = fract(t * 0.9f);
  float m = ph(t, 1.1f, 1.5f);
  fc(lerp(-16.0f, 12.0f, u), lerp(-14.0f, 0.0f, u), 3.0f);
  fc(lerp(-16.0f, 12.0f, u), lerp(14.0f, 0.0f, u), 3.0f);
  fc(14.0f, 0.0f, 7.0f + 2.0f * sinf(t * 8.0f) * m);
  kc(14.0f, 0.0f, 3.0f * (1.0f - m));
  if (m > 0.0f) {
    float rr = 9.0f + 14.0f * fract(t * 1.2f);
    dc(14.0f, 0.0f, rr);
  }
}

static void ic_sino(float t) {
  float decay = 1.0f - 0.5f * clamp01((t - 1.0f) / 2.5f);
  float ang = 0.4f * sinf(t * 10.0f) * decay;
  rt(ang, 0.0f, -22.0f);
  fc(0.0f, -20.0f, 2.5f);
  fc(0.0f, -7.0f, 11.0f);
  fr(-11.0f, -7.0f, 22.0f, 13.0f);
  fr(-15.0f, 6.0f, 30.0f, 4.0f);
  fc(0.0f, 13.0f + 2.0f * sinf(t * 10.0f + 1.0f), 3.5f);
  rt(0.0f, 0.0f, 0.0f);
  float k = fract(t * 1.4f);
  if (k < 0.7f) {
    dc(-22.0f, -4.0f, 4.0f + 8.0f * k);
    dc(22.0f, -4.0f, 4.0f + 8.0f * k);
  }
}

static void ic_email(float t) {
  float pop = spring(ph(t, 0.0f, 0.5f));
  zm(0.8f + 0.2f * pop);
  float o = ease(ph(t, 0.4f, 0.9f));
  dr(-14.0f, -22.0f - 6.0f * o, 28.0f, 20.0f);
  tl(-10.0f, -16.0f - 6.0f * o, 6.0f, -16.0f - 6.0f * o);
  fr(-22.0f, -10.0f, 44.0f, 28.0f);
  float ay = lerp(2.0f, -22.0f, o);
  tk(-22.0f, -10.0f, 0.0f, ay);
  tk(22.0f, -10.0f, 0.0f, ay);
  float bd = 7.0f * spring(ph(t, 0.9f, 1.3f));
  if (bd > 1.0f) {
    fc(20.0f, -12.0f, bd + 1.5f);
    kc(20.0f, -12.0f, bd);
    fc(20.0f, -12.0f, bd - 1.5f);
    kx(19.0f, -14.0f, "1", 1.0f);
  }
}

static void ic_ok(float t) {
  float p = spring(ph(t, 0.0f, 0.45f));
  fc(0.0f, 0.0f, 22.0f * p);
  float u = ph(t, 0.35f, 0.85f);
  float p1 = clamp01(u * 2.0f);
  float p2 = clamp01(u * 2.0f - 1.0f);
  tk(-10.0f, 1.0f, lerp(-10.0f, -3.0f, p1), lerp(1.0f, 8.0f, p1));
  if (p2 > 0.0f) tk(-3.0f, 8.0f, lerp(-3.0f, 11.0f, p2), lerp(8.0f, -7.0f, p2));
  float rr = 22.0f + 14.0f * ph(t, 0.3f, 1.1f);
  if (rr < 36.0f) dc(0.0f, 0.0f, rr);
}

static void ic_erro(float t) {
  float sh = 3.0f * sinf(t * 45.0f) * (1.0f - ph(t, 0.0f, 0.7f));
  float p = spring(ph(t, 0.0f, 0.4f));
  fc(sh, 0.0f, 22.0f * p);
  if (p > 0.6f) {
    tk(-9.0f + sh, -9.0f, 9.0f + sh, 9.0f);
    tk(9.0f + sh, -9.0f, -9.0f + sh, 9.0f);
  }
}

static void ic_alerta(float t) {
  float k = 1.0f + 0.07f * sinf(t * 9.0f);
  zm(k);
  ft(0.0f, -23.0f, -25.0f, 20.0f, 25.0f, 20.0f);
  tk(0.0f, -7.0f, 0.0f, 5.0f);
  kc(0.0f, 12.0f, 2.2f);
  zm(1.0f);
  float rr = 24.0f + 6.0f * fract(t * 1.3f);
  if (fract(t * 1.3f) < 0.5f) {
    ln(0.0f, -rr, -rr * 1.1f, rr * 0.8f);
  }
}

static void ic_timer(float t) {
  float u = fract(t / 2.4f);
  float f = ph(u, 0.0f, 0.9f);
  float flip = ph(u, 0.9f, 1.0f);
  rt(PIF * flip, 0.0f, 0.0f);
  fr(-14.0f, -25.0f, 28.0f, 3.0f);
  fr(-14.0f, 22.0f, 28.0f, 3.0f);
  ln(-12.0f, -22.0f, 0.0f, 0.0f);
  ln(12.0f, -22.0f, 0.0f, 0.0f);
  ln(-12.0f, 22.0f, 0.0f, 0.0f);
  ln(12.0f, 22.0f, 0.0f, 0.0f);
  float tp = 1.0f - f;
  ft(-12.0f * tp, -22.0f * tp, 12.0f * tp, -22.0f * tp, 0.0f, 0.0f);
  ft(-12.0f * f, 22.0f, 12.0f * f, 22.0f, 0.0f, 22.0f - 22.0f * f);
  if (f < 1.0f && flip < 0.01f) {
    for (int i = 0; i < 8; i++) {
      float yy = fract(t * 3.0f + i * 0.125f) * 22.0f;
      dp(0.0f, yy);
    }
  }
  rt(0.0f, 0.0f, 0.0f);
}

static void ic_relogio(float t) {
  float cs = clk();
  float hh = cs >= 0.0f ? cs / 3600.0f : t * 0.7f;
  float mm = cs >= 0.0f ? cs / 60.0f : t * 8.0f;
  float k = ease(ph(t, 0.2f, 1.3f));
  float pop = spring(ph(t, 0.0f, 0.4f));
  zm(0.8f + 0.2f * pop);
  dc(0.0f, 0.0f, 23.0f);
  dc(0.0f, 0.0f, 22.0f);
  for (int i = 0; i < 12; i++) {
    float a = i * PIF / 6.0f;
    float r0 = (i % 3 == 0) ? 16.0f : 19.0f;
    ln(sinf(a) * r0, -cosf(a) * r0, sinf(a) * 21.0f, -cosf(a) * 21.0f);
  }
  float am = mm * PIF / 30.0f * k;
  float ah = hh * PIF / 6.0f * k;
  tk(0.0f, 0.0f, sinf(ah) * 11.0f, -cosf(ah) * 11.0f);
  tl(0.0f, 0.0f, sinf(am) * 17.0f, -cosf(am) * 17.0f);
  fc(0.0f, 0.0f, 2.5f);
}

static void ic_coracao(float t) {
  float b = fmaxf(0.0f, sinf(t * 7.0f));
  zm(0.9f + 0.12f * b * b + 0.1f * spring(ph(t, 0.0f, 0.4f)));
  fc(-9.0f, -8.0f, 10.0f);
  fc(9.0f, -8.0f, 10.0f);
  ft(-18.5f, -4.0f, 18.5f, -4.0f, 0.0f, 21.0f);
  kc(-12.0f, -12.0f, 2.0f);
  zm(1.0f);
  for (int i = 0; i < 3; i++) {
    float u = fract(t * 0.7f + i * 0.33f);
    float x = -16.0f + i * 16.0f + 3.0f * sinf(t * 3.0f + i);
    float y = 20.0f - u * 46.0f;
    if (u < 0.8f) {
      ln(x - 1.0f, y, x + 1.0f, y);
      ln(x, y - 1.0f, x, y + 1.0f);
    }
  }
}

static void ic_raio(float t) {
  float on = fract(t * 3.0f) > 0.12f ? 1.0f : 0.0f;
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.3f)));
  if (on > 0.5f) {
    ft(6.0f, -26.0f, -10.0f, 3.0f, -1.0f, 3.0f);
    ft(6.0f, -26.0f, -1.0f, 3.0f, 2.0f, -6.0f);
    ft(2.0f, -6.0f, -1.0f, 3.0f, 11.0f, -6.0f);
    ft(-1.0f, 3.0f, -6.0f, 26.0f, 11.0f, -6.0f);
  }
  zm(1.0f);
  for (int i = 0; i < 6; i++) {
    float a = i * 1.0472f + 0.3f;
    float r0 = 21.0f + 3.0f * fract(t * 2.0f + i * 0.2f);
    float r1 = r0 + 4.0f;
    if (fract(t * 3.0f + i * 0.17f) > 0.5f) ln(cosf(a) * r0, sinf(a) * r0, cosf(a) * r1, sinf(a) * r1);
  }
}

static void ic_foguete(float t) {
  float go = ph(t, 0.6f, 3.0f);
  float sx = (1.0f - ph(t, 0.0f, 0.6f)) * sinf(t * 60.0f) * 1.2f;
  float up = go * go * 20.0f;
  rt(0.0f, 0.0f, 0.0f);
  for (int i = 0; i < 6; i++) {
    float yy = fract(t * 2.5f + i * 0.17f) * 56.0f - 28.0f;
    ln(-20.0f + (i % 2) * 40.0f, yy, -20.0f + (i % 2) * 40.0f, yy + 6.0f);
  }
  float yo = -up * 0.5f;
  ft(sx, -26.0f + yo, sx - 8.0f, -10.0f + yo, sx + 8.0f, -10.0f + yo);
  fr(sx - 8.0f, -10.0f + yo, 16.0f, 22.0f);
  kc(sx, -2.0f + yo, 4.5f);
  dc(sx, -2.0f + yo, 4.0f);
  ft(sx - 8.0f, 4.0f + yo, sx - 16.0f, 16.0f + yo, sx - 8.0f, 12.0f + yo);
  ft(sx + 8.0f, 4.0f + yo, sx + 16.0f, 16.0f + yo, sx + 8.0f, 12.0f + yo);
  float fl = 8.0f + 8.0f * fabsf(sinf(t * 30.0f)) + go * 6.0f;
  ft(sx - 5.0f, 12.0f + yo, sx + 5.0f, 12.0f + yo, sx, 12.0f + yo + fl);
}

static void ic_estrela(float t) {
  float rot = t * 0.9f;
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)) + 0.05f * sinf(t * 6.0f));
  for (int i = 0; i < 5; i++) {
    float a0 = -PIF / 2.0f + i * 1.2566f + rot * 0.0f;
    float ox = cosf(a0) * 25.0f;
    float oy = sinf(a0) * 25.0f;
    float lx = cosf(a0 - 0.6283f) * 10.0f;
    float ly = sinf(a0 - 0.6283f) * 10.0f;
    float rx = cosf(a0 + 0.6283f) * 10.0f;
    float ry = sinf(a0 + 0.6283f) * 10.0f;
    ft(0.0f, 0.0f, ox, oy, lx, ly);
    ft(0.0f, 0.0f, ox, oy, rx, ry);
  }
  zm(1.0f);
  for (int i = 0; i < 4; i++) {
    float z = sinf(PIF * fract(t * 1.1f + i * 0.25f)) * 3.0f;
    float sx = (i < 2 ? -1.0f : 1.0f) * (22.0f + (i % 2) * 3.0f);
    float sy = (i % 2 == 0 ? -1.0f : 1.0f) * 16.0f;
    ln(sx - z, sy, sx + z, sy);
    ln(sx, sy - z, sx, sy + z);
  }
}

static void ic_cafe(float t) {
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  dc(15.0f, 3.0f, 7.0f);
  dc(15.0f, 3.0f, 6.0f);
  fr(-14.0f, -6.0f, 26.0f, 22.0f);
  kr(-12.0f, -4.0f, 22.0f, 3.0f);
  fr(-19.0f, 17.0f, 36.0f, 3.0f);
  for (int k = 0; k < 3; k++) {
    for (int j = 0; j < 9; j++) {
      float x = -8.0f + k * 8.0f + 3.0f * sinf(t * 3.0f + j * 0.6f + k * 2.0f);
      float y = -9.0f - j * 1.8f;
      dp(x, y);
      dp(x + 1.0f, y);
    }
  }
}

static void ic_bug(float t) {
  float cx = 3.0f * sinf(t * 2.0f);
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  for (int i = 0; i < 3; i++) {
    float y = -1.0f + i * 7.0f;
    float w = 3.0f * sinf(t * 14.0f + i * 2.0f);
    tl(cx - 8.0f, y, cx - 17.0f, y + w);
    tl(cx + 8.0f, y, cx + 17.0f, y - w);
  }
  ln(cx - 3.0f, -12.0f, cx - 8.0f, -21.0f + 2.0f * sinf(t * 8.0f));
  ln(cx + 3.0f, -12.0f, cx + 8.0f, -21.0f - 2.0f * sinf(t * 8.0f));
  fc(cx, -9.0f, 6.0f);
  fc(cx, 6.0f, 11.0f);
  kl(cx, -2.0f, cx, 17.0f);
  kc(cx - 5.0f, 4.0f, 2.0f);
  kc(cx + 5.0f, 8.0f, 2.0f);
  kc(cx - 3.0f, -10.0f, 1.2f);
  kc(cx + 3.0f, -10.0f, 1.2f);
}

static void ic_lampada(float t) {
  float on = ph(t, 0.35f, 0.5f);
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  if (on > 0.5f) fc(0.0f, -8.0f, 13.0f); else dc(0.0f, -8.0f, 13.0f);
  if (on > 0.5f) {
    fr(-6.0f, 2.0f, 12.0f, 8.0f);
  } else {
    ln(-6.0f, 2.0f, -6.0f, 10.0f);
    ln(6.0f, 2.0f, 6.0f, 10.0f);
  }
  fr(-6.0f, 11.0f, 12.0f, 3.0f);
  fr(-4.0f, 15.0f, 8.0f, 2.0f);
  if (on > 0.5f) {
    kl(-4.0f, -3.0f, -2.0f, -9.0f);
    kl(-2.0f, -9.0f, 0.0f, -4.0f);
    kl(0.0f, -4.0f, 2.0f, -9.0f);
    kl(2.0f, -9.0f, 4.0f, -3.0f);
    for (int i = 0; i < 8; i++) {
      float a = i * 0.7854f + 0.39f;
      float r1 = 19.0f + 4.0f * sinf(t * 8.0f + i);
      ln(cosf(a) * 18.0f, sinf(a) * 18.0f - 8.0f, cosf(a) * r1 + cosf(a) * 4.0f, sinf(a) * r1 + sinf(a) * 4.0f - 8.0f);
    }
  }
}

static void ic_musica(float t) {
  float bo = 2.0f * sinf(t * 6.0f);
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  fc(-10.0f, 14.0f + bo, 6.0f);
  fc(10.0f, 10.0f - bo, 6.0f);
  fr(-6.0f, -14.0f + bo, 3.0f, 28.0f);
  fr(14.0f, -18.0f - bo, 3.0f, 28.0f);
  tl(-6.0f, -14.0f + bo, 16.0f, -18.0f - bo);
  tl(-6.0f, -10.0f + bo, 16.0f, -14.0f - bo);
}

static void ic_wifi(float t) {
  float lv = fract(t * 1.0f) * 4.0f;
  float cnt = floorf(lv);
  fc(0.0f, 17.0f, 3.0f);
  for (int k = 1; k < 4; k++) {
    if (k <= cnt || t > 2.5f) {
      float rr = 9.0f * k + 2.0f;
      for (int i = 0; i <= 28; i++) {
        float a = -2.356f + i * 0.0589f;
        dp(cosf(a) * rr, 17.0f + sinf(a) * rr);
        dp(cosf(a) * (rr - 1.0f), 17.0f + sinf(a) * (rr - 1.0f));
      }
    }
  }
}

static void ic_bateria(float t) {
  float lv = fract(t * 0.5f);
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  dr(-22.0f, -11.0f, 40.0f, 22.0f);
  dr(-21.0f, -10.0f, 38.0f, 20.0f);
  fr(18.0f, -4.0f, 4.0f, 8.0f);
  fr(-19.0f, -8.0f, 34.0f * lv, 16.0f);
  tk(-3.0f, -8.0f, -7.0f, 1.0f);
  tk(-7.0f, 1.0f, 1.0f, 1.0f);
  tk(1.0f, 1.0f, -3.0f, 8.0f);
}

static void ic_nuvem(float t) {
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  float by = 3.0f * sinf(t * 6.0f);
  fc(-12.0f, 6.0f, 9.0f);
  fc(2.0f, -2.0f, 13.0f);
  fc(15.0f, 6.0f, 10.0f);
  fr(-12.0f, 6.0f, 27.0f, 10.0f);
  kt(2.0f, -9.0f + by, -5.0f, -1.0f + by, 9.0f, -1.0f + by);
  tk(2.0f, -2.0f + by, 2.0f, 11.0f + by);
}

static void ic_cadeado(float t) {
  float cl = ease(ph(t, 0.3f, 0.8f));
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  float sy = -9.0f - 8.0f * (1.0f - cl);
  dc(0.0f, sy, 9.0f);
  dc(0.0f, sy, 8.0f);
  fr(-15.0f, -2.0f, 30.0f, 24.0f);
  kc(0.0f, 8.0f, 3.5f);
  kr(-1.0f, 8.0f, 2.0f, 8.0f);
}

static void ic_chat(float t) {
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  fr(-24.0f, -18.0f, 48.0f, 28.0f);
  ft(-14.0f, 10.0f, -4.0f, 10.0f, -16.0f, 21.0f);
  for (int i = 0; i < 3; i++) {
    kc(-10.0f + i * 10.0f, -4.0f - 4.0f * fmaxf(0.0f, sinf(t * 7.0f - i * 1.0f)), 3.0f);
  }
}

static void ic_sol(float t) {
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  fc(0.0f, 0.0f, 10.0f);
  rt(t * 0.8f, 0.0f, 0.0f);
  for (int i = 0; i < 12; i++) {
    float a = i * 0.5236f;
    float r1 = (i % 2 == 0) ? 26.0f : 21.0f;
    tl(cosf(a) * 15.0f, sinf(a) * 15.0f, cosf(a) * r1, sinf(a) * r1);
  }
  rt(0.0f, 0.0f, 0.0f);
}

static void ic_lua(float t) {
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  fc(-3.0f, 0.0f, 18.0f);
  kc(6.0f, -6.0f, 15.0f);
  for (int i = 0; i < 3; i++) {
    float z = sinf(PIF * fract(t * 0.9f + i * 0.33f)) * 3.0f;
    float sx = 12.0f + i * 7.0f;
    float sy = -16.0f + i * 14.0f;
    ln(sx - z, sy, sx + z, sy);
    ln(sx, sy - z, sx, sy + z);
  }
}

static void ic_engrenagem(float t) {
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  for (int i = 0; i < 8; i++) {
    rt(t * 1.1f + i * 0.7854f, 0.0f, 0.0f);
    fr(-3.0f, -25.0f, 6.0f, 9.0f);
  }
  rt(0.0f, 0.0f, 0.0f);
  fc(0.0f, 0.0f, 18.0f);
  kc(0.0f, 0.0f, 7.0f);
}

static void ic_alvo(float t) {
  float u = ease(ph(t, 0.2f, 0.7f));
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  dc(0.0f, 0.0f, 23.0f);
  dc(0.0f, 0.0f, 22.0f);
  dc(0.0f, 0.0f, 14.0f);
  fc(0.0f, 0.0f, 6.0f);
  float dx = (1.0f - u) * 26.0f;
  float wob = (u >= 1.0f) ? 1.5f * sinf(t * 30.0f) * (1.0f - ph(t, 0.7f, 1.4f)) : 0.0f;
  tk(dx + 0.0f, -dx + wob, dx + 9.0f, -dx - 9.0f + wob);
  tk(dx + 9.0f, -dx - 9.0f + wob, dx + 6.0f, -dx - 9.0f + wob);
  if (u >= 1.0f) {
    kc(0.0f, 0.0f, 2.0f);
  }
}

static void ic_fogo(float t) {
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  float sw = 3.0f * sinf(t * 9.0f);
  float h = 3.0f * sinf(t * 13.0f);
  fc(0.0f, 8.0f, 14.0f);
  ft(-13.0f, 6.0f, 13.0f, 6.0f, sw, -26.0f + h);
  ft(-13.0f, 6.0f, -4.0f, -10.0f, 0.0f, 0.0f);
  ft(13.0f, 6.0f, 6.0f, -6.0f, 2.0f, 0.0f);
  kc(0.0f, 12.0f, 8.0f);
  kt(-8.0f, 11.0f, 8.0f, 11.0f, sw * 0.5f, -7.0f);
  fc(0.0f, 15.0f, 4.0f);
  ft(-4.0f, 14.0f, 4.0f, 14.0f, sw * 0.3f, 6.0f);
}

static void ic_festa(float t) {
  float u = ph(t, 0.1f, 1.8f);
  ft(-27.0f, 26.0f, -19.0f, 9.0f, -10.0f, 24.0f);
  tl(-19.0f, 9.0f, -10.0f, 24.0f);
  for (int i = 0; i < 30; i++) {
    float a = -1.2f + (rnd01(i * 7919 + 13) - 0.5f) * 2.4f;
    float sp = 16.0f + rnd01(i * 104729 + 977) * 40.0f;
    float x = -14.0f + cosf(a) * sp * u * 1.5f;
    float y = 8.0f + sinf(a) * sp * u * 1.1f + 14.0f * u * u;
    int k = i % 3;
    if (u > 0.0f) {
      if (k == 0) fr(x, y, 3.0f, 2.0f);
      if (k == 1) fc(x, y, 1.5f);
      if (k == 2) ln(x, y, x + 3.0f, y + 2.0f);
    }
  }
}

static void ic_subiu(float t) {
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  float fl = fract(t * 1.5f);
  ft(0.0f, -26.0f, -15.0f, -6.0f, 15.0f, -6.0f);
  fr(-6.0f, -6.0f, 12.0f, 16.0f);
  for (int i = 0; i < 3; i++) {
    float y = 16.0f + 6.0f * i - fl * 6.0f;
    if (y < 26.0f) fr(-6.0f + i * 0.0f, y, 12.0f, 3.0f);
  }
  float z = sinf(PIF * fract(t * 1.1f)) * 3.0f;
  ln(20.0f - z, -18.0f, 20.0f + z, -18.0f);
  ln(20.0f, -18.0f - z, 20.0f, -18.0f + z);
}

static void ic_moeda(float t) {
  float w = cosf(t * 4.0f);
  float aw = fabsf(w) * 20.0f + 1.0f;
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  for (int i = -20; i <= 20; i++) {
    float u = i / 20.0f;
    float hh = sqrtf(fmaxf(0.0f, 1.0f - u * u)) * 21.0f;
    fr(u * aw, -hh, 1.2f, hh * 2.0f);
  }
  if (fabsf(w) > 0.55f) kx(-3.0f, -5.0f, "$", 2.0f);
}

static void ic_commit(float t) {
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  tl(-28.0f, 0.0f, -9.0f, 0.0f);
  tl(9.0f, 0.0f, 28.0f, 0.0f);
  dc(0.0f, 0.0f, 9.0f);
  dc(0.0f, 0.0f, 8.0f);
  fc(0.0f, 0.0f, 3.0f + 2.0f * sinf(t * 8.0f));
  float u = fract(t * 1.2f);
  fc(-28.0f + u * 56.0f, 0.0f, 1.5f);
}

static void ic_zzz(float t) {
  for (int i = 0; i < 3; i++) {
    float u = fract(t * 0.5f + i * 0.33f);
    float sz = 1.0f + i * 0.0f;
    float x = -14.0f + u * 22.0f + i * 4.0f;
    float y = 14.0f - u * 34.0f;
    float k = 1.0f + 2.0f * u;
    if (u < 0.9f) tx(x, y, "Z", k);
  }
}

static void ic_dado(float t) {
  float roll = ph(t, 0.0f, 1.4f);
  float v = 1.0f + floorf(fmodf(t * 12.0f, 6.0f));
  if (roll >= 1.0f) v = 5.0f;
  float sh = (1.0f - roll) * 2.0f * sinf(t * 40.0f);
  rt((1.0f - roll) * 0.4f * sinf(t * 18.0f), 0.0f, 0.0f);
  dr(-17.0f + sh, -17.0f, 34.0f, 34.0f);
  dr(-16.0f + sh, -16.0f, 32.0f, 32.0f);
  if (v == 1.0f || v == 3.0f || v == 5.0f) fc(sh, 0.0f, 3.0f);
  if (v >= 2.0f) { fc(-9.0f + sh, -9.0f, 3.0f); fc(9.0f + sh, 9.0f, 3.0f); }
  if (v >= 4.0f) { fc(9.0f + sh, -9.0f, 3.0f); fc(-9.0f + sh, 9.0f, 3.0f); }
  if (v == 6.0f) { fc(-9.0f + sh, 0.0f, 3.0f); fc(9.0f + sh, 0.0f, 3.0f); }
  rt(0.0f, 0.0f, 0.0f);
}

static void ic_chuva(float t) {
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  fc(-12.0f, -8.0f, 8.0f);
  fc(1.0f, -15.0f, 11.0f);
  fc(13.0f, -8.0f, 9.0f);
  fr(-12.0f, -8.0f, 25.0f, 9.0f);
  for (int i = 0; i < 6; i++) {
    float x = -14.0f + i * 5.6f;
    float y = 6.0f + fmodf(t * 26.0f + rnd01(i * 7919 + 3) * 22.0f, 22.0f);
    ln(x, y, x - 2.0f, y + 4.0f);
  }
}

static void ic_nublado(float t) {
  zm(0.85f + 0.15f * spring(ph(t, 0.0f, 0.4f)));
  float dx = 2.0f * sinf(t * 2.0f);
  fc(-9.0f + dx, 6.0f, 9.0f);
  fc(4.0f + dx, -2.0f, 13.0f);
  fc(17.0f + dx, 6.0f, 10.0f);
  fr(-9.0f + dx, 6.0f, 27.0f, 10.0f);
  dc(-14.0f, -14.0f, 6.0f);
}

struct IconDef { const char* nome; const char* apelidos; unsigned short ms; void (*draw)(float); };
static const IconDef G_ICONS[] = {
    {"trofeu", "trofeu,trophy,conquista,achievement,vitoria", 4200, ic_trofeu},
    {"agenda", "agenda,calendario,calendar,reuniao,evento,lembrete", 4200, ic_agenda},
    {"pr", "pr,pullrequest,pull,revisao,review", 4000, ic_pr},
    {"merge", "merge,mesclar,aprovado,approved", 4000, ic_merge},
    {"sino", "sino,bell,notificacao,notification,alerta_sino,aviso", 3800, ic_sino},
    {"email", "email,mail,carta,mensagem_email,correio", 4000, ic_email},
    {"ok", "ok,check,feito,sucesso,done,pronto", 3000, ic_ok},
    {"erro", "erro,error,falha,fail,x,cancelado", 3000, ic_erro},
    {"alerta", "alerta,warning,atencao,cuidado,perigo", 3600, ic_alerta},
    {"timer", "timer,ampulheta,hourglass,cronometro,tempo", 4600, ic_timer},
    {"relogio", "relogio,clock,horas,hora", 3800, ic_relogio},
    {"coracao", "coracao,heart,amor,carinho,love", 3600, ic_coracao},
    {"raio", "raio,energia,lightning,zap,bolt,rapido", 3000, ic_raio},
    {"foguete", "foguete,rocket,deploy_ok,lancamento,launch", 4000, ic_foguete},
    {"estrela", "estrela,star,destaque,favorito,favorite", 3600, ic_estrela},
    {"cafe", "cafe,coffee,pausa,break", 4200, ic_cafe},
    {"bug", "bug,inseto,erro_codigo,defeito", 4000, ic_bug},
    {"lampada", "lampada,ideia,idea,bulb,insight,dica", 4000, ic_lampada},
    {"musica", "musica,music,nota,som,playlist", 4000, ic_musica},
    {"wifi", "wifi,internet,conectado,rede,online", 3600, ic_wifi},
    {"bateria", "bateria,battery,carregando,charging,energia_bateria", 4000, ic_bateria},
    {"nuvem", "nuvem,cloud,deploy,upload,nuvem_deploy,publicado", 4200, ic_nuvem},
    {"cadeado", "cadeado,lock,seguro,seguranca,protegido", 3600, ic_cadeado},
    {"chat", "chat,mensagem,message,conversa,comentario,comment", 4000, ic_chat},
    {"sol", "sol,sun,bomdia,dia,manha", 4000, ic_sol},
    {"lua", "lua,moon,boanoite,noite,dormir", 4200, ic_lua},
    {"engrenagem", "engrenagem,gear,build,config,configuracao,ajuste", 4000, ic_engrenagem},
    {"alvo", "alvo,target,meta,objetivo,goal", 4000, ic_alvo},
    {"fogo", "fogo,fire,streak,sequencia,quente,hot", 3600, ic_fogo},
    {"festa", "festa,confete,party,celebracao,celebrar,parabens", 4200, ic_festa},
    {"subiu", "subiu,levelup,nivel,upgrade,evoluiu,xp", 3800, ic_subiu},
    {"moeda", "moeda,coin,dinheiro,pagamento,cifrao,venda", 4000, ic_moeda},
    {"commit", "commit,git,salvo,push,versao", 3600, ic_commit},
    {"zzz", "zzz,sono,sleep,cansada,sonolenta", 4200, ic_zzz},
    {"dado", "dado,dice,sorte,aleatorio,sortear,random", 3800, ic_dado},
    {"chuva", "chuva,rain,garoa,tempestade,molhado", 4000, ic_chuva},
    {"nublado", "nublado,cloudy,tempo,clima,previsao", 4000, ic_nublado},
};
static const int G_ICONS_N = 37;
