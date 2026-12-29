// despertador.cpp — ver despertador.h.
#include "despertador.h"
#include <Preferences.h>
#include <time.h>
#include "app.h"
#include "audio.h"
#include "despertador_logic.h"
#include "painel.h"

static despertador::Agenda agenda;
static despertador::Galo galo;
static bool noApp = false, cantando = false, soando = false;
static unsigned long desde = 0, proximo = 0;
static uint32_t retomar = 0;  // começou a cantar sozinho e a placa reiniciou no meio

static void marcarSolo(uint32_t quando) {
  Preferences p;
  p.begin("despertador", false);
  p.putUInt("solo", quando);
  p.end();
}

static void gravar() {
  Preferences p;
  p.begin("despertador", false);
  p.putBytes("h", agenda.h, sizeof agenda.h);
  p.putInt("n", agenda.n);
  p.end();
}

void despertadorBegin() {
  Preferences p;
  p.begin("despertador", true);
  const int n = p.getInt("n", 0);
  if (n > 0 && n <= despertador::MAX && p.getBytes("h", agenda.h, sizeof agenda.h) == sizeof agenda.h) agenda.n = n;
  retomar = p.getUInt("solo", 0);
  p.end();
}

void despertadorGuardar(const uint32_t* h, int n) {
  despertador::Agenda nova;
  for (int i = 0; i < n && i < despertador::MAX; i++) nova.h[nova.n++] = h[i];
  if (nova.n == agenda.n && !memcmp(nova.h, agenda.h, sizeof nova.h)) return;  // poupa a flash
  agenda = nova;
  gravar();
}

void despertadorNoApp(bool tocando) {
  if (noApp && !tocando) eye.clearIcons();
  noApp = tocando;
}

void despertadorGalo(const char* hora) {
  emotions.despertar();
  eye.clearIcons();
  eye.showIcon("bicho_galo", hora, 8000);
  gimbal.gesture(GimbalGesture::ESPREGUICAR);
}

bool despertadorCalar() {
  if (cantando) {
    cantando = soando = false;
    marcarSolo(0);
    audioParar();
    eye.clearIcons();
    return true;
  }
  if (!noApp) return false;
  noApp = false;
  eye.clearIcons();
  painelDespertei();
  return true;
}

bool despertadorCantando() { return cantando; }

void despertadorTick(unsigned long agora) {
  if (noApp && !ponte.pronta()) noApp = false;
  static unsigned long olhar = 0;
  if (agora - olhar > 1000) {
    olhar = agora;
    const int antes = agenda.n;
    const uint32_t hora = (uint32_t)time(nullptr);
    bool toca = agenda.venceu(hora);
    if (agenda.n != antes) gravar();
    if (retomar && hora > 1700000000u) {
      if (hora - retomar < despertador::TOTAL_MS / 1000) toca = true; else marcarSolo(0);
      retomar = 0;
    }
    if (toca && !noApp) { marcarSolo(hora); cantando = true; desde = proximo = agora; Serial.println(F("[despertador] o app nao apareceu: canto eu.")); }
  }
  if (!cantando) return;
  if (agora - desde > despertador::TOTAL_MS) { despertadorCalar(); return; }
  if ((long)(agora - proximo) >= 0) {
    proximo = agora + despertador::CICLO_MS;
    char hora[6];
    time_t t = time(nullptr);
    struct tm tmv;
    localtime_r(&t, &tmv);
    snprintf(hora, sizeof hora, "%02d:%02d", tmv.tm_hour % 24, tmv.tm_min % 60);
    despertadorGalo(hora);
    galo.comecar();
    soando = true;
  }
  static int16_t bloco[320];
  while (soando && audioEspaco() >= 320) {
    galo.gerar(bloco, 320);
    audioTocar(bloco, 320);
    if (galo.acabou()) { audioFimDaFala(); soando = false; }
  }
}
