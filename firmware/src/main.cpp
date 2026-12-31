// main.cpp — GLaDOS Assistant (ESP32-S3)
// Só o esqueleto: cria os objetos e chama os módulos. O mapa dos pedaços
// está em app.h. Sem Wi-Fi e sem ponte, tudo continua funcionando offline.
#include "app.h"
#include "gesto.h"
#include "rede.h"
#include "audio.h"
#include "despertador.h"
#include "jogos.h"
#include "painel.h"
#include "portal.h"
#include "voz_cliente.h"

// Os 8 KB do core não bastam: responder() vindo do app estourava a pilha.
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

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
  Serial.setRxBufferSize(1024);  // um pedido do app cabe inteiro
  Serial.begin(SERIAL_BAUD);
  delay(500);
  randomSeed(esp_random());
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
  painelBegin();
  despertadorBegin();
  jogosBegin();
  if (redeSituacao() == RedeSit::SEM) portalAbrir();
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
  if (a != antes) {
    antes = a;
    eye.setActivity(a);
    if (a == EyeActivity::PENSANDO) { eye.refletir(2600); if (!gimbal.gesturing()) gimbal.gesture(GimbalGesture::PENSAR); }
    else eye.refletir(0);
  }
  // Algo perto do sensor: olho e cabeça vão atrás, sem o passeio do olhar no meio.
  if (seguidor.seguindo() && !jogosNaTela()) eye.fitar(lroundf(seguidor.x()), lroundf(seguidor.y()), 600);
  eye.setAudioLevel(audioNivel());
  eye.setProgresso(pomo.fracaoRestante(agora));
  eye.tick(agora);
  // Alguém falando com ela: a cabeça para, porque o motor faz barulho ao lado do microfone.
  // Dançando, a escuta da sala não conta: a música abre uma atrás da outra, e ela nunca sairia do lugar.
  const bool ouvindo = vozEstado() == VozEstado::OUVINDO || vozEstado() == VozEstado::ENVIANDO;
  gimbal.quieta(ouvindo && !(vozDeFundo() && gimbal.dancando()));
  gimbal.falando(eye.isSpeaking(), audioNivel());
  // Jogando, a tela fica virada para a pessoa. No fim da partida ela ainda pode reagir com um gesto.
  if (jogosNaTela()) { gimbal.look(0, 0); gimbal.postura(0, 0); gimbalTick(agora); return; }
  // Dormindo, a cabeça fica caída e parada.
  if (emotions.dormindo()) { gimbal.look(0, 6); gimbal.postura(0, 0); gimbalTick(agora); return; }
  // O gimbal segue o olho, e cada humor segura a cabeça do seu jeito.
  int bx = 0, by = 0;
  emotions.lookBias(bx, by);
  int lx, ly;
  eye.getCabeca(lx, ly);
  gimbal.look(lx, ly);
  gimbal.postura(bx, by);
  if (seguidor.seguindo()) gimbal.mirar(seguidor.graus(), seguidor.y());
  gimbalTick(agora);
}

void loop() {
  unsigned long agora = millis();
  redeTick(agora);
  comandosTick();
  painelTick(agora);
  portalTick(agora);
  botaoTick(agora);
  rostoTick(agora);
  offline.tick(agora);
  notifier.tick(agora);
  ponteUiTick(agora);
  audioTick(agora);
  vozTick(agora);
  despertadorTick(agora);
  jogosTick(agora);
  rotinasTick(agora);
  delay(2);  // o olho se limita a ~30 quadros/s sozinho; o gimbal, a 50 Hz
}
