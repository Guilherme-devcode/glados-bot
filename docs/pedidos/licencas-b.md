# Licenças — frente B

Nenhuma dependência nova no firmware nem nos testes.

| Item | Uso | Licença |
| --- | --- | --- |
| Driver I2S legado (`driver/i2s.h`) | já vem no core Arduino 2.0.17 (ESP-IDF 4.4) | do ESP-IDF; não conferida nesta frente |
| OpenSSL (`libcrypto`) | só no teste de PC, já usado pelo `ponte_test` | não conferida nesta frente |
| `78/xiaozhi-esp32` e `lafvintech/LAFVIN-AI-Chatbot` | só consulta de números de pinos; nenhum código copiado | MIT (conferida no `LICENSE`) |
| microWakeWord | só citado em `docs/VOZ.md` | Apache-2.0 (conferida) |
| ESP-SR | só citado como não usar | "ESPRESSIF MIT", restrita a produtos Espressif (conferida); palavra personalizada é paga |
