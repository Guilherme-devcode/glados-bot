#pragma once
// config.h — TODA a configuração da GLaDOS Assistant em um só lugar.
//
// ATENÇÃO — PINOUT NÃO CONFIRMADO:
// O anúncio da LAFVIN não publica o pinout deste kit específico.
// Os valores abaixo são os padrões mais comuns para ESP32-S3 +
// SSD1306 I2C e servos MG90S, e estavam no firmware inicial
// (glados-esp32-firmware/glados_firmware.ino). Quando o kit chegar,
// confira o manual / a placa e ajuste só aqui. Nada de pinos
// espalhados pelo código.

#include <Arduino.h>

// ---------- OLED 0,96" SSD1306 128x64 I2C ----------
#define OLED_SDA_PIN 8
#define OLED_SCL_PIN 9
#define OLED_ADDR 0x3C  // se a tela ficar apagada, tente 0x3D
#define OLED_WIDTH 128
#define OLED_HEIGHT 64
// Clock do I2C. 800 kHz dá ~30 quadros/s fluidos. Se a tela mostrar lixo ou
// piscar, baixe para 400000.
#define OLED_I2C_HZ 800000

// ---------- Gimbal 2-DOF, servos MG90S ----------
#define SERVO_PAN_PIN 5   // esquerda / direita
#define SERVO_TILT_PIN 6  // cima / baixo
#define SERVO_PAN_CENTER 90
#define SERVO_TILT_CENTER 90
#define SERVO_MIN_ANGLE 20
#define SERVO_MAX_ANGLE 160
#define SERVO_STEP_DEG 2  // movimento suave: graus por tick

// ---------- Botão e gesto ----------
#define BUTTON_PIN 0      // BOOT — segurar 2 s troca PET / GLADOS
#define BUTTON_HOLD_MS 2000
#define GESTURE_PIN -1    // -1 = desativado; ponha aqui o pino do
                          // módulo de gestos do kit, quando confirmar

// ---------- Geral ----------
#define SERIAL_BAUD 115200
#define TIMEZONE "America/Fortaleza"
#define DEFAULT_USER_NAME "Guilherme"

// ===== SEÇÃO REDE (frente A): daqui até o fim do clima =====
// ---------- Wi-Fi / LLM ----------
// Os valores reais ficam em secrets.h (copie secrets.example.h).
// Sem secrets.h, tudo abaixo fica vazio e a assistente funciona
// offline — sem Wi-Fi, sem LLM, sem drama.
#if __has_include("secrets.h")
#include "secrets.h"
#endif
#ifndef WIFI_SSID
#define WIFI_SSID ""
#endif
#ifndef WIFI_PASS
#define WIFI_PASS ""
#endif
#ifndef LLM_API_KEY
#define LLM_API_KEY ""
#endif
#ifndef LLM_BASE_URL
#define LLM_BASE_URL "https://api.openai.com/v1"
#endif
#ifndef LLM_MODEL
#define LLM_MODEL "gpt-4o-mini"
#endif
#ifndef LLM_ENDPOINT
#define LLM_ENDPOINT "https://api.openai.com/v1/chat/completions"
#endif
#ifndef LLM_TIMEOUT_MS
#define LLM_TIMEOUT_MS 15000
#endif
#ifndef LLM_MAX_TOKENS
#define LLM_MAX_TOKENS 220
#endif

// ---------- Notificações (ícones no lugar do olho) ----------
// NOTIFY_TOKEN: senha do endpoint HTTP /notify (vazio = endpoint desligado).
// GITHUB_REPO ("dono/repo"): avisa com o ícone de PR quando abrir um PR novo.
// GITHUB_TOKEN é opcional (repo privado / limite maior de requisições).
#ifndef NOTIFY_TOKEN
#define NOTIFY_TOKEN ""
#endif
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
// Pinos do I2S. O do kit LAFVIN NÃO foi confirmado: -1 = áudio desligado, e o resto
// funciona igual. Candidatos e como conferir: docs/VOZ.md. Defina em secrets.h.
// Não repita os pinos do OLED (8/9), dos servos (5/6) nem do BOOT (0): com conflito
// o áudio não liga e o Serial avisa.
#ifndef AUDIO_MIC_SCK_PIN
#define AUDIO_MIC_SCK_PIN -1  // relógio de bit do microfone (SCK/BCLK)
#endif
#ifndef AUDIO_MIC_WS_PIN
#define AUDIO_MIC_WS_PIN -1   // WS/LRCK do microfone
#endif
#ifndef AUDIO_MIC_SD_PIN
#define AUDIO_MIC_SD_PIN -1   // dados do microfone para o ESP32
#endif
#ifndef AUDIO_SPK_BCLK_PIN
#define AUDIO_SPK_BCLK_PIN -1 // relógio de bit do amplificador (ignorado em full-duplex)
#endif
#ifndef AUDIO_SPK_LRC_PIN
#define AUDIO_SPK_LRC_PIN -1  // LRC/WS do amplificador (ignorado em full-duplex)
#endif
#ifndef AUDIO_SPK_DIN_PIN
#define AUDIO_SPK_DIN_PIN -1  // dados do ESP32 para o amplificador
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
#define AUDIO_VOLUME 70  // alto-falante, 0 a 100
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
