#pragma once
// config.h — TODA a configuração da GLaDOS Assistant em um só lugar.
//
// PLACA: LAFVIN ESP32-S3 Desktop AI Gimbal Robot (ESP32-S3 N16R8).
// Pinos confirmados no diagrama de componentes da LAFVIN
// (lafvintech/LAFVIN-Desktop-AI-Gimbal-Robot, docs/source/_static/
// Introduction/1.component.png e 13.wiring.png, lidos em 24/12/2026).
// O que NÃO está publicado: o endereço I2C da tela (0x3C é o padrão do
// SSD1306 0,96"; se a tela ficar apagada, tente 0x3D). Mude pinos só aqui.

#include <Arduino.h>

// ---------- OLED 0,96" SSD1306 128x64 I2C ----------
#define OLED_SDA_PIN 13  // conector da tela: G, 5V, SCL, SDA
#define OLED_SCL_PIN 14
#define OLED_ADDR 0x3C  // se a tela ficar apagada, tente 0x3D
#define OLED_WIDTH 128
#define OLED_HEIGHT 64
// Clock do I2C. 400 kHz é o máximo do SSD1306 pela folha de dados e o que
// vale com o fio da tela do kit. Dá ~20 quadros/s. 800000 costuma funcionar
// e fica mais fluido; se a tela mostrar lixo, volte para 400000.
#define OLED_I2C_HZ 400000

// ---------- Gimbal 2-DOF, servos MG90S ----------
// Os servos puxam muita corrente: ligue a bateria 18650 e a chave POWER.
// Só no USB a placa reinicia quando os dois servos mexem juntos.
#define SERVO_PAN_PIN 11   // servo horizontal: esquerda / direita
#define SERVO_TILT_PIN 12  // servo vertical: cima / baixo
#define SERVO_PAN_CENTER 90
#define SERVO_TILT_CENTER 90
#define SERVO_MIN_ANGLE 20
#define SERVO_MAX_ANGLE 160
// Amplitude, velocidade e gestos: gimbal_logic.h.

// ---------- Botões ----------
#define BUTTON_PIN 0      // BOOT — segurar 2 s troca PET / GLADOS
#define BUTTON_HOLD_MS 2000
#define BUTTON_UP_PIN 40    // UP — aumenta o volume
#define BUTTON_DOWN_PIN 39  // DOWN — diminui o volume

// ---------- Sensor de gestos PAJ7620U2 (I2C próprio) ----------
// Barramento separado da tela (Wire1). Aceno troca de modo; cima/baixo
// faz que sim; esquerda/direita deixa a GLaDOS curiosa; mão girando, tonta. Gesto NUNCA aprova
// tarefa da ponte: isso é só o botão BOOT. 0 = desliga o sensor.
#define GESTURE_ENABLED 1
#define GESTURE_SDA_PIN 41
#define GESTURE_SCL_PIN 42
#define GESTURE_I2C_HZ 400000
#define GESTURE_POLL_MS 60

// ---------- LED RGB WS2812 ----------
// Apagado no uso normal; âmbar piscando quando um plano da ponte espera o BOOT.
#define RGB_LED_PIN 48
#define RGB_LED_BRILHO 24  // 0–255; baixo de propósito (fica na mesa, de frente)

// ---------- Geral ----------
#define SERIAL_BAUD 115200
#define TIMEZONE "America/Fortaleza"
#define DEFAULT_USER_NAME "Guilherme"

// ===== SEÇÃO REDE (frente A): daqui até o fim do clima =====
// ---------- Wi-Fi ----------
// Os valores reais ficam em secrets.h (copie secrets.example.h).
// Sem secrets.h, tudo abaixo fica vazio e a assistente funciona
// offline — sem Wi-Fi, sem drama.
#if __has_include("secrets.h")
#include "secrets.h"
#endif
#ifndef WIFI_SSID
#define WIFI_SSID ""
#endif
#ifndef WIFI_PASS
#define WIFI_PASS ""
#endif

// ---------- Notificações (ícones no lugar do olho) ----------
// O POST /notify não tem senha aqui: usa a chave da ponte, que fica na NVS.
// GITHUB_REPO ("dono/repo"): avisa com o ícone de PR quando abrir um PR novo.
// GITHUB_TOKEN é opcional (repo privado / limite maior de requisições).
#ifndef GITHUB_REPO
#define GITHUB_REPO ""
#endif
#ifndef GITHUB_TOKEN
#define GITHUB_TOKEN ""
#endif
#ifndef GITHUB_POLL_MS
#define GITHUB_POLL_MS 120000
#endif
// Ícones espontâneos (de vez em quando, sozinha): intervalo em ms; 0 = desliga.
#ifndef AMBIENT_ICON_MIN_MS
#define AMBIENT_ICON_MIN_MS 300000
#endif
#ifndef AMBIENT_ICON_MAX_MS
#define AMBIENT_ICON_MAX_MS 900000
#endif

// ---------- Clima (Open-Meteo, sem chave) ----------
// Padrão: Sobral, CE. Troque pelas suas coordenadas em secrets.h.
#ifndef WEATHER_LAT
#define WEATHER_LAT "-3.69"
#endif
#ifndef WEATHER_LON
#define WEATHER_LON "-40.35"
#endif
// ===== fim da SEÇÃO REDE =====

// ===== SEÇÃO ÁUDIO (frente B) =====
// Pinos do I2S no diagrama da LAFVIN (mesma fonte do topo): microfone digital com o
// L/R no GND (canal esquerdo) e amplificador MAX98357A. Para desligar o áudio, defina
// -1 em secrets.h; o resto funciona igual. Pino repetido também desliga, com aviso.
#ifndef AUDIO_MIC_SCK_PIN
#define AUDIO_MIC_SCK_PIN 5  // relógio de bit do microfone (SCK/BCLK)
#endif
#ifndef AUDIO_MIC_WS_PIN
#define AUDIO_MIC_WS_PIN 4   // WS/LRCK do microfone
#endif
#ifndef AUDIO_MIC_SD_PIN
#define AUDIO_MIC_SD_PIN 6   // dados do microfone para o ESP32
#endif
#ifndef AUDIO_SPK_BCLK_PIN
#define AUDIO_SPK_BCLK_PIN 15 // relógio de bit do amplificador (ignorado em full-duplex)
#endif
#ifndef AUDIO_SPK_LRC_PIN
#define AUDIO_SPK_LRC_PIN 16  // LRC/WS do amplificador (ignorado em full-duplex)
#endif
#ifndef AUDIO_SPK_DIN_PIN
#define AUDIO_SPK_DIN_PIN 7  // dados do ESP32 para o amplificador
#endif
// 1 = microfone e amplificador dividem SCK e WS numa porta só (usa os pinos MIC_SCK/MIC_WS).
#ifndef AUDIO_I2S_DUPLEX
#define AUDIO_I2S_DUPLEX 0
#endif
// Canal do microfone: 0 = esquerdo (L/R no GND), 1 = direito (L/R no 3V3).
#ifndef AUDIO_MIC_CANAL_DIREITO
#define AUDIO_MIC_CANAL_DIREITO 0
#endif
// Ganho do microfone: deslocamento de 32 para 16 bits. 16 = sem ganho; cada 1 a menos dobra.
#ifndef AUDIO_MIC_DESLOC
#define AUDIO_MIC_DESLOC 13
#endif
#ifndef AUDIO_VOLUME
#define AUDIO_VOLUME 70  // ao ligar, 0 a 100; UP e DOWN mudam na hora
#endif
// Buffers fixos em amostras (potência de 2; 16384 = 1 s = 32 KB de RAM cada).
#ifndef AUDIO_MIC_BUFFER
#define AUDIO_MIC_BUFFER 16384
#endif
#ifndef AUDIO_SPK_BUFFER
#define AUDIO_SPK_BUFFER 16384
#endif
// Privacidade. 0 = o microfone só abre depois do gatilho (duplo toque no BOOT) e fecha
// no fim da fala. 1 = fica sempre aberto e manda à ponte cada fala que ouvir, para a
// palavra de ativação ser reconhecida no PC.
#ifndef VOZ_ESCUTA_CONTINUA
#define VOZ_ESCUTA_CONTINUA 0
#endif
#define AUDIO_TEM_MIC (AUDIO_MIC_SCK_PIN >= 0 && AUDIO_MIC_WS_PIN >= 0 && AUDIO_MIC_SD_PIN >= 0)
#if AUDIO_I2S_DUPLEX
#define AUDIO_TEM_SPK (AUDIO_TEM_MIC && AUDIO_SPK_DIN_PIN >= 0)
#else
#define AUDIO_TEM_SPK (AUDIO_SPK_BCLK_PIN >= 0 && AUDIO_SPK_LRC_PIN >= 0 && AUDIO_SPK_DIN_PIN >= 0)
#endif
// ===== fim da SEÇÃO ÁUDIO =====

// Botão: toque curto (<0,7 s) = tapinha; segurar 2 s = troca de modo.

// ---------- Ponte com o PC (Claude Code, repositório glados-assistant) ----------
// Vazio = acha o PC por mDNS (_glados-ponte._tcp). A chave NÃO fica aqui: entra
// uma vez pelo Serial com "ponte chave <hex>" e fica na NVS.
#ifndef PONTE_HOST
#define PONTE_HOST ""
#endif
#ifndef PONTE_PORTA
#define PONTE_PORTA 8787
#endif
