// weather.cpp — ver weather.h.
#include "weather.h"
#include "http_tarefa.h"
#include "rede.h"

static const unsigned long VALE_MS = 3600000UL;     // mais velho que isso não é "agora"
static const unsigned long RENOVA_MS = 900000UL;    // a Open-Meteo atualiza a cada 15 min
static const unsigned long REPETE_MS = 60000UL;     // depois de uma falha
static const unsigned long ESPERA_MS = 25000UL;     // quem perguntou não espera mais que isso

static Clima ultimo;
static unsigned long lidoEm = 0;
static unsigned long pedidoEm = 0;
static bool jaPediu = false;
static bool perguntaram = false;
static bool chegou = false;
static unsigned long perguntaEm = 0;

static bool fresco(unsigned long limite) { return ultimo.ok && millis() - lidoEm < limite; }

static void pedirClima() {
  if (httpPedir(HttpTipo::CLIMA)) { pedidoEm = millis(); jaPediu = true; }
}

Clima weatherFetch() {
  if (fresco(VALE_MS)) return ultimo;
  if (redeConectada()) {
    pedirClima();  // sem efeito se já houver um andando
    perguntaram = true;
    chegou = false;
    perguntaEm = millis();
  }
  return Clima();
}

bool weatherBuscando() { return perguntaram && !chegou; }

bool weatherTake(Clima& c) {
  if (!perguntaram) return false;
  if (!chegou && millis() - perguntaEm < ESPERA_MS) return false;
  c = chegou && fresco(VALE_MS) ? ultimo : Clima();
  perguntaram = chegou = false;
  return true;
}

void weatherResposta(const HttpResposta& r) {
  if (r.ok) {
    ultimo.ok = true;
    ultimo.temp = r.temp;
    ultimo.codigo = r.codigo;
    lidoEm = millis();
  }
  if (perguntaram) chegou = true;
}

void weatherTick(unsigned long agora) {
  if (!redeConectada() || redeRelogioUtc() == 0 || fresco(RENOVA_MS)) return;
  if (jaPediu && agora - pedidoEm < REPETE_MS) return;
  pedirClima();
}
