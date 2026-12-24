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

Preencha o Wi-Fi. **Nunca commite** `secrets.h` nem `config.json` —
estão no `.gitignore`. Sem eles, tudo funciona offline. Não há chave
de API: a conversa vai pela ponte com o PC (`docs/PONTE.md`).

### Wi-Fi

O robô liga sem esperar a rede. Se ela não vier em 15 s, ou cair
depois, ele tenta de novo após 1, 2, 4... até 60 s, sozinho, e acerta
o relógio (NTP) a cada volta. O IP aparece no Serial.

Clima e GitHub usam HTTPS com as raízes da Mozilla embutidas em
`data/cert/x509_crt_bundle`, e só depois que o relógio acertou. Para
atualizar as raízes, veja `tools/gen_cert_bundle.py`.

### Avisos de fora (`POST /notify`)

Usa a mesma chave da ponte (`npm run parear` no PC e
`ponte chave <hex>` no Serial). Sem chave, a porta nem abre. Do PC:

```bash
python3 tools/notificar.py <ip-do-robo> --icone foguete --texto "deploy ok" --falar
```

| Resposta | Motivo |
|---|---|
| 401 | assinatura errada, ou relógio do PC a mais de 30 s do robô |
| 405 | só POST; nada vale pela URL |
| 409 | aviso repetido (cada um tem nonce único) |
| 429 | mais de 48 avisos na janela de 30 s |
| 503 | robô sem relógio, sem chave, ou ligado há menos de 30 s |

O conteúdo é assinado, não cifrado: quem está na sua rede consegue ler
o texto do aviso, mas não consegue forjar nem repetir.

### Watchdog

Se o `loop()` ou a tarefa de rede travar por 10 s, a placa reinicia.
Código novo que espere mais que isso de propósito deve chamar
`redeAlimentar()` (`rede.h`).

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
```

## 6. Testes

```bash
python3 -m pytest tests/ -v
# ou, sem pytest:
python3 tests/test_offline.py

# firmware no PC (Debian/Ubuntu: apt install g++ openssl libssl-dev libmbedtls-dev)
bash tests/host/run_all.sh
```
