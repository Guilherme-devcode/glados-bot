// main.cpp — GLaDOS Assistant (ESP32-S3)
// Só o esqueleto: cria os objetos e chama os módulos. O mapa dos pedaços
// está em app.h. Sem Wi-Fi e sem ponte, tudo continua funcionando offline.
#include "app.h"
#include "rede.h"
#include "audio.h"
#include "voz_cliente.h"

Modo modo = MODO_GLADOS;
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1, OLED_I2C_HZ, OLED_I2C_HZ);
GladosEye eye(&display);
EmotionEngine emotions;
Gimbal gimbal;
OfflineAssistant offline;
GladosMemory memory;
Notifier notifier;
Ponte ponte;

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(500);
  randomSeed(analogRead(0));
  botaoBegin();

  memory.begin();
  if (!eye.begin()) {
    Serial.println(F("OLED nao encontrado. Confira SDA/SCL e o endereco 0x3C/0x3D em config.h."));
  }
  gimbal.begin();
  emotions.trigger(EmotionTrigger::ACORDAR);

  redeBegin();
  notifier.begin();
  ponte.begin();
  audioBegin();
  vozBegin();
  rotinasBegin();
  eye.setPetMode(modo == MODO_PET);
  mostrarAjuda();
  falar(gladosSaudacao());
}

// Microfone manda no rosto; depois, qualquer espera pelo PC. A fala cobre as duas sozinha.
static EyeActivity atividade() {
  switch (vozEstado()) {
    case VozEstado::OUVINDO:
    case VozEstado::ENVIANDO: return EyeActivity::OUVINDO;
    case VozEstado::PENSANDO: return EyeActivity::PENSANDO;
    default: return ponteTrabalhando() ? EyeActivity::PENSANDO : EyeActivity::NENHUMA;
  }
}

// Humor -> rosto, olhar e gimbal.
static void rostoTick(unsigned long agora) {
  emotions.tick(agora);
  // O humor pode mudar sozinho (tédio, esfriar): o rosto acompanha, suave.
  eye.setExpression(emotions.eyeExpression());
  EyeActivity a = atividade();
  static EyeActivity antes = EyeActivity::NENHUMA;
  if (a != antes) { antes = a; eye.setActivity(a); }
  eye.setAudioLevel(audioNivel());
  eye.tick(agora);
  // Emoção move o olhar (e o gimbal segue o olho)
  int bx = 0, by = 0;
  emotions.lookBias(bx, by);
  int lx, ly;
  eye.getLook(lx, ly);
  gimbal.look(lx + bx, ly + by);
  gimbalTick(agora);
}

void loop() {
  unsigned long agora = millis();
  redeTick(agora);
  comandosTick();
  botaoTick(agora);
  rostoTick(agora);
  offline.tick(agora);
  notifier.tick(agora);
  ponteUiTick(agora);
  audioTick(agora);
  vozTick(agora);
  rotinasTick(agora);
  delay(2);  // o olho se limita a ~30 quadros/s sozinho; o gimbal, a 50 Hz
}
