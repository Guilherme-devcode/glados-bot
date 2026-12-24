# Setup — instalar e gravar

## 1. Placa e pinos

Placa: **LAFVIN ESP32-S3 Desktop AI Gimbal Robot**. O `platformio.ini`
já está no ambiente `lafvin-gimbal` (16 MB de flash, PSRAM octal).

| Peça | Pinos (GPIO) |
|---|---|
| Módulo | ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM) |
| Tela OLED SSD1306 0,96" I2C | SDA 13, SCL 14 (endereço não publicado: `0x3C`, ou `0x3D`) |
| Sensor de gestos PAJ7620U2 | I2C próprio: SDA 41, SCL 42 |
| Servo horizontal (pan) | 11 |
| Servo vertical (tilt) | 12 |
| Microfone I2S (canal esquerdo) | WS 4, SCK 5, SD 6 |
| Amplificador MAX98357A | DIN 7, BCLK 15, LRC 16 |
| Botões | BOOT 0, UP 40, DOWN 39 |
| LED RGB WS2812 | 48 |

Fonte: diagrama de componentes da LAFVIN, no repositório público
`lafvintech/LAFVIN-Desktop-AI-Gimbal-Robot` (lido em 24/12/2026).
Todos os pinos ficam em `firmware/src/config.h`.

O que não está publicado e fica para conferir na placa:

- **Endereço da tela.** `0x3C` é o padrão do SSD1306 de 0,96". Tela apagada:
  troque para `0x3D` em `config.h`.
- **Sentido dos servos.** Se a cabeça olhar para o lado contrário do olho,
  troque o sinal em `Gimbal::look` (`gimbal.cpp`).
- **Clock da tela.** Fica em 400 kHz (o máximo da folha de dados). 800 kHz
  costuma funcionar e deixa a animação mais fluida.

Alimentação: os servos precisam da bateria 18650 ligada e da chave POWER em
ON. Só no USB a placa reinicia quando os dois servos mexem juntos.

Gestos: aceno troca PET/GLADOS, cima/baixo faz que sim, esquerda/direita
deixa a GLaDOS curiosa. Gesto nunca aprova tarefa da ponte; isso é só o
botão BOOT. Para desligar o sensor, `GESTURE_ENABLED 0` em `config.h`.

### Voltar ao firmware de fábrica

O firmware original do kit é o Xiao Zhi da LAFVIN ("xiaozhi_gimbal" 2.2.6,
ESP-IDF 5.5.3). O código da placa não é público; a LAFVIN publica só a
imagem pronta.

1. Abra o LAFVIN Web Flasher no Chrome ou no Edge:
   https://lafvintech.github.io/Lafvin_Web_Flasher/
2. Escolha **LAFVIN Desktop AI Gimbal Robot** e a versão 2.2.6.
3. Conecte o robô pelo USB-C segurando o BOOT, e grave.

Sem o site: a mesma imagem (`LA076_261014.bin`, 9 MB, imagem completa) fica
no repositório `lafvintech/Lafvin_Web_Flasher`, em
`firmware/LA076/LAFVIN_Desktop_AI_Gimbal_Robot/`. Grave no endereço 0:

```bash
esptool.py --chip esp32s3 write_flash 0x0 LA076_261014.bin
```

Gravar o glados-bot apaga o Xiao Zhi, e vice-versa. As duas gravações são
reversíveis.

## 2. Segredos

```bash
cp config.example.json config.json
cp firmware/src/secrets.example.h firmware/src/secrets.h
```

Preencha Wi-Fi e, se quiser LLM, a chave. **Nunca commite**
`secrets.h` nem `config.json` — estão no `.gitignore`. Sem eles,
tudo funciona offline.

## 3. PlatformIO (recomendado)

```bash
pio run -t upload
pio device monitor -b 115200
```

- Placa: ESP32S3 Dev Module
- Bibliotecas (já no `platformio.ini`): Adafruit SSD1306, Adafruit
  GFX, ESP32Servo, ArduinoJson

## 4. Arduino IDE

Abra `firmware/arduino-ide/glados_assistant.ino` (versão de um só
arquivo, mesma ideia, condensada). Placa ESP32S3 Dev Module.
Bibliotecas: Adafruit SSD1306, Adafruit GFX, ESP32Servo.
Monitor Serial em 115200, digite `ajuda`.

## 5. Simulador (sem hardware)

```bash
cd simulator
python3 glados_sim.py
# com LLM:
OPENAI_API_KEY=sua_chave python3 glados_sim.py
```

## 6. Testes

```bash
python3 -m pytest tests/ -v
# ou, sem pytest:
python3 tests/test_offline.py
```
