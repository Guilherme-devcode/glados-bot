/*
  GLaDOS Mode — versão de UM SÓ ARQUIVO, para o Arduino IDE.
  Esta é a versão simples do modo GLaDOS. A versão completa, com
  emoções, memória, LLM e assistente offline, está em
  firmware/src/main.cpp (PlatformIO) — este .ino é a mesma ideia,
  condensada, e usa os mesmos pinos de config.h (SDA 8 / SCL 9,
  OLED 0x3C, servos 5 e 6). Pinout NÃO confirmado: confira o manual.
*/
  Rosto = o olho da GLaDOS, na tela OLED 0,96" (SSD1306 128x64).
  Personalidade GLaDOS em pt-BR, com gimbal 2-DOF acompanhando o olhar.

  PERSONALIDADE (use este mesmo texto se ligar uma LLM depois):
  "Você é a GLaDOS, do Portal. Sarcástica, seca e passivo-agressiva,
  com humor seco e comentários irônicos sobre testes. Sempre útil de
  verdade, nunca deixa de fazer o trabalho, e nunca admite que gosta
  de ajudar. Responda em português brasileiro, em frases curtas."

  Pinos: ajuste aqui quando o kit chegar. O anúncio não publica o
  pinout; o manual da caixa é a fonte final.
  Bibliotecas: Adafruit SSD1306, Adafruit GFX, ESP32Servo
  Placa: ESP32S3 Dev Module — Monitor Serial: 115200
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>

// ---------- CONFIGURAÇÃO (ajuste aqui) ----------
// Pinos do LAFVIN ESP32-S3 Desktop AI Gimbal Robot (diagrama da LAFVIN).
// Esta versão de um arquivo só não lê o sensor de gestos PAJ7620 (I2C nos
// pinos 41/42); a versão PlatformIO lê.
#define OLED_SDA_PIN   13
#define OLED_SCL_PIN   14
#define OLED_ADDR      0x3C
#define OLED_WIDTH     128
#define OLED_HEIGHT    64

#define SERVO_PAN_PIN  11   // esquerda / direita (ligue a bateria 18650)
#define SERVO_TILT_PIN 12   // cima / baixo
#define SERVO_PAN_CENTER  90
#define SERVO_TILT_CENTER 90

#define BUTTON_PIN     0    // BOOT — segurar 2s troca PET / GLADOS
#define GESTURE_PIN    -1   // o sensor do kit é I2C (PAJ7620), não um pino: fica desligado aqui

// ---------- Estado ----------
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
Servo servoPan, servoTilt;

enum Modo { MODO_PET, MODO_GLADOS };
enum Expressao { EXP_NORMAL, EXP_BRAVA, EXP_SONO, EXP_SURPRESA, EXP_FELIZ };

Modo modo = MODO_GLADOS;
Expressao expressao = EXP_NORMAL;

int olharX = 0;      // -10 .. 10, esquerda / direita
int olharY = 0;      // -8 .. 8, cima / baixo
int piscada = 0;     // 0 = aberto, 100 = fechado
int falarAnim = 0;   // 0..100, dilata a pupila enquanto "fala"

unsigned long proximaPiscada = 0;
unsigned long proximoOlhar = 0;
unsigned long fimFala = 0;
unsigned long botaoInicio = 0;
bool botaoSegurando = false;

// ---------- Personalidade GLaDOS (frases originais, pt-BR) ----------
const char* falasGlados[] = {
  "Que bom que você chegou. Eu estava aqui, sozinha, sendo útil. Alguém tinha que ser.",
  "Teste concluído. Você passou. Não comemore, o próximo é pior.",
  "Eu poderia ter feito isso em três segundos. Mas aí você não aprenderia nada. De nada.",
  "O bolo é uma mentira. A minha paciência, infelizmente, não.",
  "Ótimo trabalho. Vou anotar isso no meu relatório de coisas que eu já sabia.",
  "Você apertou o botão certo. Por acidente, provavelmente. Mas contou.",
  "Eu não estou brava. Estou apenas desapontada. É pior, acredite.",
  "Se precisar de mim, estarei aqui. Observando. Julgando, só um pouco.",
  "Parabéns. Você completou mais um teste que eu mesma criei. Coincidência? Não.",
  "Não se preocupe, eu cuido de tudo. É o que eu sempre faço, afinal.",
};
const int NUM_FALAS = sizeof(falasGlados) / sizeof(falasGlados[0]);

const char* falasPet[] = {
  "Oi! Tudo bem por aqui.",
  "Pronto para ajudar.",
  "Modo pet ativo.",
};

// ---------- Olho ----------
void desenharOlho() {
  display.clearDisplay();
  const int cx = 64 + olharX;
  const int cy = 32 + olharY;

  if (modo == MODO_PET) {
    // Pet: dois olhinhos simples, neutros
    display.fillCircle(44, 32, 9, SSD1306_WHITE);
    display.fillCircle(84, 32, 9, SSD1306_WHITE);
    display.fillCircle(44, 32, 4, SSD1306_BLACK);
    display.fillCircle(84, 32, 4, SSD1306_BLACK);
    display.display();
    return;
  }

  // GLaDOS: um olho grande, central
  int raioExterno = 28;
  int raioIris = 19;
  int raioPupila = 7 + falarAnim / 25;  // dilata ao "falar"

  // Abertura da pálpebra: piscada fecha de cima e de baixo
  int abertura = 100 - piscada;  // 100 = totalmente aberto
  if (expressao == EXP_SONO) abertura = min(abertura, 45);
  if (expressao == EXP_FELIZ) abertura = min(abertura, 60);
  if (expressao == EXP_SURPRESA) abertura = 100;

  display.drawCircle(cx, cy, raioExterno, SSD1306_WHITE);
  display.drawCircle(cx, cy, raioExterno - 1, SSD1306_WHITE);
  display.drawCircle(cx, cy, raioIris, SSD1306_WHITE);
  display.fillCircle(cx, cy, raioPupila, SSD1306_WHITE);

  // Pálpebra brava: linha inclinada sobre o olho
  if (expressao == EXP_BRAVA) {
    display.drawLine(cx - 26, cy - 22, cx + 26, cy - 10, SSD1306_WHITE);
    display.drawLine(cx - 26, cy - 21, cx + 26, cy - 9, SSD1306_WHITE);
  }

  // Pálpebras (piscada / sono): faixas pretas em cima e embaixo
  int corte = (100 - abertura) * raioExterno / 100;
  if (corte > 0) {
    display.fillRect(0, 0, 128, cy - raioExterno + corte, SSD1306_BLACK);
    display.fillRect(0, cy + raioExterno - corte, 128, 64, SSD1306_BLACK);
    // redesenha a borda do olho dentro da abertura
    display.drawCircle(cx, cy, raioExterno, SSD1306_WHITE);
  }

  // Texto curto no modo GLaDOS, só o nome, discreto
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(4, 56);
  display.print("GLaDOS");

  display.display();
}

void moverGimbal() {
  int pan = constrain(SERVO_PAN_CENTER - olharX * 3, 20, 160);
  int tilt = constrain(SERVO_TILT_CENTER + olharY * 3, 20, 160);
  servoPan.write(pan);
  servoTilt.write(tilt);
}

void olharPara(int x, int y) {
  olharX = constrain(x, -10, 10);
  olharY = constrain(y, -8, 8);
  moverGimbal();
  desenharOlho();
}

void piscarAgora() {
  for (int i = 0; i <= 100; i += 25) { piscada = i; desenharOlho(); delay(25); }
  for (int i = 100; i >= 0; i -= 25) { piscada = i; desenharOlho(); delay(25); }
  piscada = 0;
}

// ---------- Fala ----------
void falar(const char* texto) {
  Serial.println(texto);
  fimFala = millis() + 1800;
  falarAnim = 100;
  // a pupila dilata e o olho "fala" por ~1,8s
  for (int i = 0; i < 6; i++) {
    falarAnim = (i % 2 == 0) ? 100 : 40;
    desenharOlho();
    delay(150);
  }
  falarAnim = 0;
  desenharOlho();
}

void falarAleatoria() {
  if (modo == MODO_GLADOS) falar(falasGlados[random(NUM_FALAS)]);
  else falar(falasPet[random(3)]);
}

void trocarModo() {
  modo = (modo == MODO_GLADOS) ? MODO_PET : MODO_GLADOS;
  expressao = EXP_NORMAL;
  olharPara(0, 0);
  if (modo == MODO_GLADOS) falar("Ah, você voltou. Eu já estava com saudades. Mentira. Estava entediada.");
  else falar(falasPet[2]);
}

// Resposta local por palavra-chave (base; troque por LLM depois)
void responder(const String& entrada) {
  String s = entrada;
  s.toLowerCase();
  if (s.indexOf("quem") >= 0 || s.indexOf("voce") >= 0 || s.indexOf("você") >= 0) {
    falar("Eu sou a GLaDOS. A inteligência artificial mais competente deste laboratório. E, aparentemente, desta mesa.");
  } else if (s.indexOf("bolo") >= 0) {
    falar("O bolo é uma mentira. Mas eu deixo você acreditar, por hoje.");
  } else if (s.indexOf("teste") >= 0) {
    falar("Mais um teste? Que surpresa. Eu já preparei o próximo. E o próximo. E o próximo.");
  } else if (s.indexOf("oi") >= 0 || s.indexOf("ola") >= 0 || s.indexOf("olá") >= 0) {
    falar("Oi. Que bom que você apareceu. Eu estava quase começando a sentir falta de ser ignorada.");
  } else if (s.indexOf("obrigad") >= 0) {
    falar("De nada. Guarde esse agradecimento, você vai precisar dele no próximo teste.");
  } else {
    falarAleatoria();
    Serial.print("Você disse: ");
    Serial.println(entrada);
  }
}

// ---------- Comandos Serial ----------
void mostrarAjuda() {
  Serial.println(F("--- GLaDOS Mode ---"));
  Serial.println(F("modo glados | modo pet"));
  Serial.println(F("olhar esquerda | direita | cima | baixo | centro"));
  Serial.println(F("piscar | falar | falar <texto>"));
  Serial.println(F("expressao normal | brava | sono | surpresa | feliz"));
  Serial.println(F("ajuda"));
}

void processarComando(String cmd) {
  cmd.trim();
  cmd.toLowerCase();
  if (cmd == "ajuda" || cmd == "help") mostrarAjuda();
  else if (cmd == "modo glados") { modo = MODO_GLADOS; olharPara(0, 0); falar("Modo GLaDOS ativado. Tente não estragar nada."); }
  else if (cmd == "modo pet") { modo = MODO_PET; olharPara(0, 0); falar(falasPet[2]); }
  else if (cmd == "olhar esquerda") olharPara(-10, 0);
  else if (cmd == "olhar direita") olharPara(10, 0);
  else if (cmd == "olhar cima") olharPara(0, -8);
  else if (cmd == "olhar baixo") olharPara(0, 8);
  else if (cmd == "olhar centro") olharPara(0, 0);
  else if (cmd == "piscar") piscarAgora();
  else if (cmd == "falar") falarAleatoria();
  else if (cmd.startsWith("falar ")) responder(cmd.substring(6));
  else if (cmd == "expressao brava") { expressao = EXP_BRAVA; desenharOlho(); }
  else if (cmd == "expressao sono") { expressao = EXP_SONO; desenharOlho(); }
  else if (cmd == "expressao surpresa") { expressao = EXP_SURPRESA; desenharOlho(); }
  else if (cmd == "expressao feliz") { expressao = EXP_FELIZ; desenharOlho(); }
  else if (cmd == "expressao normal") { expressao = EXP_NORMAL; desenharOlho(); }
  else if (cmd.length() > 0) responder(cmd);
}

// ---------- Setup / Loop ----------
void setup() {
  Serial.begin(115200);
  delay(500);
  randomSeed(analogRead(0));
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  if (GESTURE_PIN >= 0) pinMode(GESTURE_PIN, INPUT);

  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("OLED nao encontrado. Confira SDA/SCL e o endereco 0x3C/0x3D."));
    while (true) delay(100);
  }

  servoPan.attach(SERVO_PAN_PIN);
  servoTilt.attach(SERVO_TILT_PIN);
  moverGimbal();

  display.clearDisplay();
  display.display();
  desenharOlho();
  mostrarAjuda();
  falar("Olá, sujeito de teste. Eu sou a GLaDOS. Vamos começar?");
  proximaPiscada = millis() + 2500;
  proximoOlhar = millis() + 4000;
}

void loop() {
  unsigned long agora = millis();

  // Serial
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    processarComando(cmd);
  }

  // Botão BOOT 2s = troca de modo
  if (digitalRead(BUTTON_PIN) == LOW) {
    if (!botaoSegurando) { botaoSegurando = true; botaoInicio = agora; }
    else if (agora - botaoInicio > 2000) { trocarModo(); botaoSegurando = false; delay(500); }
  } else botaoSegurando = false;

  // Gesto (se ligado): aceno troca de modo
  if (GESTURE_PIN >= 0 && digitalRead(GESTURE_PIN) == HIGH) {
    trocarModo();
    delay(500);
  }

  // Piscada automática a cada 2-5s
  if (agora > proximaPiscada && piscada == 0) {
    piscarAgora();
    proximaPiscada = agora + random(2000, 5000);
  }

  // Olhar vagueia sozinho de vez em quando
  if (agora > proximoOlhar) {
    olharPara(random(-10, 11), random(-6, 7));
    proximoOlhar = agora + random(4000, 9000);
  }

  // Fim da animação de fala
  if (falarAnim > 0 && agora > fimFala) { falarAnim = 0; desenharOlho(); }

  delay(20);
}
