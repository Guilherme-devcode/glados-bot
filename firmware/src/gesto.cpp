// gesto.cpp
#include "gesto.h"
#include "app.h"
#include "config.h"
#include "painel.h"

seguir::Seguidor seguidor;

#if GESTURE_ENABLED
#include <Wire.h>
#include <RevEng_PAJ7620.h>

static RevEng_PAJ7620 paj;
static bool vivo = false;
static const char* ultimo = "";
bool gestoAtivo() { return vivo; }
const char* gestoUltimo() { return ultimo; }
static int fingeX = 0, fingeY = 0;
static unsigned long fingeAte = 0;
void gestoFingir(int x, int y) { fingeX = x; fingeY = y; fingeAte = millis() + 2500; }
bool gestoVulto(Vulto& v) {
  if (!vivo) return false;
  v = {paj.getObjectCenterX(), paj.getObjectCenterY(), paj.getObjectSize(), paj.getObjectBrightness()};
  return true;
}
static constexpr int TENTATIVAS_INICIO = 5;
static constexpr unsigned long RETENTAR_MS = 5000;

bool SensorGesto::begin() {
  // Abre o Wire1 nos pinos do sensor antes da biblioteca: no core 2.0.x o
  // begin() sem pinos dela vira no-op com o barramento já aberto.
  Wire1.begin(GESTURE_SDA_PIN, GESTURE_SCL_PIN, GESTURE_I2C_HZ);
  // O PAJ7620 liga dormindo e pode perder as primeiras mensagens: uma tentativa só não basta.
  for (int i = 1; i <= TENTATIVAS_INICIO && !ativo_; i++) {
    ativo_ = paj.begin(&Wire1) != 0;
    if (ativo_) Serial.printf("Sensor de gestos ok (tentativa %d).\n", i);
    else delay(20);
  }
  vivo = ativo_;
  proximaTentativa_ = millis() + RETENTAR_MS;
  return ativo_;
}

static const char* nomeDoGesto(int codigo) {
  static const char* const nomes[] = {"nada", "cima", "baixo", "esquerda", "direita",
                                      "frente", "tras", "horario", "anti-horario", "aceno"};
  return codigo >= 0 && codigo <= 9 ? nomes[codigo] : "desconhecido";
}

gesto::Acao SensorGesto::tick(unsigned long agora) {
  if (!ativo_) {
    if ((long)(agora - proximaTentativa_) >= 0) {
      proximaTentativa_ = agora + RETENTAR_MS;
      ativo_ = paj.begin(&Wire1) != 0;
      vivo = ativo_;
      if (ativo_) Serial.println(F("Sensor de gestos ok (respondeu depois de ligar)."));
    }
    return gesto::Acao::NADA;
  }
  if (agora < proximaLeitura_) return gesto::Acao::NADA;
  proximaLeitura_ = agora + GESTURE_POLL_MS;
  if (seguidor.ligado()) {
    const float cabeca = gimbal.aDireita();
    int cx = 0, cy = 0, tam = 0;
    if (fingeAte && (long)(fingeAte - agora) > 0) {
      // O vulto de mentira fica parado no quarto: some da vista se a cabeça estiver longe.
      const float visto = fingeX - cabeca;
      if (fabsf(visto) <= seguir::MEIO_CAMPO) { tam = 200; cx = seguir::CENTRO - (int)(visto / seguir::MEIO_CAMPO * seguir::CENTRO); cy = fingeY; }
    } else {
      tam = paj.getObjectSize();
      if (tam >= seguir::FICA) { cx = paj.getObjectCenterX(); cy = paj.getObjectCenterY(); }
    }
    seguidor.quadro(cx, cy, tam, agora, cabeca);
  }
  int codigo = static_cast<int>(paj.readGesture());
  if (codigo != 0) {
    ultimo = nomeDoGesto(codigo);
    Serial.printf("Gesto: %s\n", ultimo);
    painelGesto(ultimo);
  }
  gesto::Acao a = gesto::acaoDoGesto(codigo);
  if (a == gesto::Acao::NADA) return a;
  if (!gesto::podeAceitar(agora, ultimoAceito_, jaAceitou_)) return gesto::Acao::NADA;
  ultimoAceito_ = agora;
  jaAceitou_ = true;
  return a;
}

#else

bool gestoAtivo() { return false; }
const char* gestoUltimo() { return ""; }
bool gestoVulto(Vulto&) { return false; }
void gestoFingir(int, int) {}
bool SensorGesto::begin() { return false; }
gesto::Acao SensorGesto::tick(unsigned long) { return gesto::Acao::NADA; }

#endif
