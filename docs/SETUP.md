# Setup — instalar e gravar

## 1. Confira os pinos (antes de gravar!)

O anúncio da LAFVIN **não publica o pinout deste kit**. Os valores
em `firmware/src/config.h` são os padrões mais comuns, herdados do
firmware inicial — não são um fato verificado do fabricante:

```cpp
OLED_SDA_PIN  8
OLED_SCL_PIN  9
OLED_ADDR     0x3C   // tente 0x3D se a tela ficar apagada
SERVO_PAN_PIN  5
SERVO_TILT_PIN 6
BUTTON_PIN    0      // BOOT
GESTURE_PIN   -1     // desativado até confirmar o pino do módulo de gestos
```

Quando o kit chegar, confira o manual e a serigrafia da placa e
ajuste só o `config.h`.

Tela apagada? Nesta ordem: 1) `0x3C` -> `0x3D`, 2) SDA/SCL da
placa, 3) scanner I2C. Servos tremendo ou reiniciando a placa?
Alimente os MG90S com 5 V externo, não só pelo USB.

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
