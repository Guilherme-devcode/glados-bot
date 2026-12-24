# Licenças

Aceitas no projeto: MIT, Apache-2.0, BSD e MPL-2.0. GPL só como programa separado. O código daqui é MIT.
Conferidas em 24/12/2026 no arquivo de licença de cada item, salvo indicação.

## No firmware

| Item | Uso | Licença |
| --- | --- | --- |
| Adafruit SSD1306 2.5.13, Adafruit GFX 1.12.1 | tela | BSD |
| Adafruit BusIO 1.17.0 | dependência das duas | MIT |
| ArduinoJson 7.4.1 | JSON | MIT |
| RevEng PAJ7620 1.5.0 | sensor de gestos | MIT |
| **ESP32Servo 3.0.6** | servos | **LGPL-2.1 ou posterior** (cabeçalho e README) |
| **WebSockets 2.6.1** (links2004) | ponte | **LGPL-2.1** |
| Arduino core ESP32 2.0.17 e ESP-IDF 4.4, com Mbed TLS e driver I2S | base | não conferidas aqui item por item |
| Raízes da Mozilla, via `certifi` 2026.10.18 | `data/cert/x509_crt_bundle`: só nomes e chaves públicas | MPL-2.0 |

**Pendência sua:** ESP32Servo e WebSockets são LGPL, fora da lista do plano, e já estavam no projeto antes dele.
Para uso pessoal não há obrigação. Se um dia você distribuir o robô ou o binário, a LGPL pede o aviso, a
licença e um jeito de trocar a biblioteca e regravar; com o código aberto e o PlatformIO, isso é atendível.

`tools/gen_cert_bundle.py` foi escrito do zero; só o formato do arquivo é o do ESP-IDF. sha256 do wheel do certifi:
`73191c47aaa79da394e8fee2dbc2ec827432cab56311122c9e47abf79e390f62`; do bundle gerado:
`3e3eeb94c14cbc03da49f8a20bd85d7e7e2c3f6c742e3379d32dae5e8f6e7cda`.

## Só nos testes e na compilação

| Item | Uso | Licença |
| --- | --- | --- |
| Mbed TLS 2.28 (`libmbedtls-dev`) | teste da cadeia TLS no PC | Apache-2.0 ou GPL-2+ |
| OpenSSL (`libcrypto`) | testes de HMAC no PC | não conferida |
| PlatformIO, pytest | compilação e testes | não conferidas |

## Só consultados

| Item | Uso | Licença |
| --- | --- | --- |
| `78/xiaozhi-esp32`, `lafvintech/LAFVIN-AI-Chatbot` | números de pinos; nenhum código copiado | MIT |
| microWakeWord | opção futura em `docs/VOZ.md` | Apache-2.0 |
| ESP-SR | **não usar**: restrito a produtos Espressif, palavra personalizada paga | "ESPRESSIF MIT" |

Voz no PC, celular e dependências da ponte: `docs/LICENCAS.md` do glados-assistant. As frases são originais,
sem falas nem vozes dos jogos.
