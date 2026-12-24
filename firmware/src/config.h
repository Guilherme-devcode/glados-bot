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
// Pinos do microfone e do alto-falante I2S entram aqui, só depois de confirmados.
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
