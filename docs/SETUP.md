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

Ficha do fabricante (página do produto e `docs/source/Introduction.rst` do repositório dele, lidos em 29/12/2026):

| Item | Valor |
|---|---|
| Tela | SSD1306 de 0,96". Só acende e apaga pontos; nas fotos oficiais, branca |
| Sensor de gestos | PAJ7620U2, mão a 5 a 15 cm. Preso no suporte que gira para os lados; não sobe nem desce com a tela |
| Microfone | digital I2S, ZTS6672 |
| Som | MAX98357A, alto-falante de 8 Ω e 1 W |
| Energia | uma 18650 de topo plano (3,7 a 4,2 V), não inclusa; carga por USB-C 5 V / 2 A |
| Tamanho | 8,68 x 5,69 x 10,38 cm de altura |

O que não está publicado e fica para conferir na placa:

- **Endereço da tela.** `0x3C` é o padrão do SSD1306 de 0,96". Tela apagada:
  troque `OLED_ADDR` para `0x3D` em `config.h` (no Arduino IDE, no topo do
  `.ino`) e grave de novo.
- **Sentido dos servos.** Se a cabeça olhar para o lado contrário do olho,
  troque o sinal em `Gimbal::look` (`gimbal.cpp`).
- **Clock da tela.** Fica em 400 kHz (o máximo da folha de dados). 800 kHz
  costuma funcionar e deixa a animação mais fluida.

Alimentação: use uma bateria 18650 de topo plano (não vem no kit) e a chave
POWER em ON. A USB-C serve para gravar e carregar; sozinha não dá conta dos
dois servos, e o robô trava ou reinicia.

Gestos: aceno troca GLADOS/PET/WHEATLEY, cima/baixo faz que sim, esquerda/direita
deixa a GLaDOS curiosa. Gesto nunca aprova tarefa da ponte; isso é só o
botão BOOT. Para desligar o sensor, `GESTURE_ENABLED 0` em `config.h`.

Para ver o que o sensor enxerga, digite `sensor` no Serial: centro (0 a 3712), tamanho em pixels (0 a 900) e brilho (0 a 255). Ele não distingue mão, rosto ou objeto. `sensor 20 1856` finge um vulto 20 graus à direita por 2,5 s, para testar sem ninguém na frente.

### Voltar ao firmware de fábrica

O firmware original do kit é o Xiao Zhi da LAFVIN ("xiaozhi_gimbal" 2.2.6,
ESP-IDF 5.5.3). O código da placa não é público; a LAFVIN publica só a
imagem pronta.

1. Abra o LAFVIN Web Flasher no Chrome ou no Edge:
   https://lafvintech.github.io/Lafvin_Web_Flasher/
2. Escolha **LAFVIN Desktop AI Gimbal Robot** e a versão 2.2.6.
3. Conecte o robô pelo USB-C, clique em **Connect**, escolha a porta e grave.
   Se a porta não aparecer, use o [modo de gravação](#modo-de-gravação).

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

**Gravar substitui o Xiao Zhi de fábrica.** Dá para restaurar pelo web
flasher da LAFVIN: veja
[Voltar ao firmware de fábrica](#voltar-ao-firmware-de-fábrica).

```bash
pio run -t upload
pio device monitor -b 115200
```

### Porta USB

A USB-C é o USB nativo do ESP32-S3, sem conversor CH340/CP2102. No Windows
ela aparece como `USB Serial Device (COMx)` ou
`USB JTAG/serial debug unit (COMx)`.

Por isso o `platformio.ini` liga `ARDUINO_USB_CDC_ON_BOOT=1`. Sem essa opção
o Serial sai nos pinos da UART0 (GPIO 43/44), o monitor fica mudo e não dá
para colar a `ponte chave <hex>` (`docs/PONTE.md`).

O robô liga normalmente sem monitor aberto. O que ele escreveu antes de você
abrir o monitor pode se perder: digite `ajuda` para conferir a conexão.

### Modo de gravação

Use quando a porta não aparece, fica sumindo e voltando, ou a gravação não
conecta.

Com bateria:

1. Desligue a chave POWER.
2. Ligue o cabo USB-C no PC.
3. Segure o botão BOOT.
4. Ligue a chave POWER.
5. Solte o BOOT.

Sem bateria (só para gravar): ligue a chave POWER, segure o BOOT, conecte o
cabo USB-C e solte o BOOT.

O número da porta COM pode mudar nesse modo. Se o robô continuar parado
depois de gravar, aperte RST.

### Placa e bibliotecas

- Placa: ESP32S3 Dev Module
- Bibliotecas (já no `platformio.ini`): Adafruit SSD1306, Adafruit
  GFX, ESP32Servo, ArduinoJson

## 4. Arduino IDE

Abra `firmware/arduino-ide/glados_assistant.ino` (versão de um só
arquivo, mesma ideia, condensada). Placa ESP32S3 Dev Module.
Bibliotecas: Adafruit SSD1306, Adafruit GFX, ESP32Servo.

No menu **Ferramentas**, antes de gravar:

| Opção | Valor |
|---|---|
| USB CDC On Boot | **Enabled** (o padrão é Disabled, e o Monitor Serial fica mudo) |
| USB Mode | Hardware CDC and JTAG |
| Flash Size | 16MB (128Mb) |
| PSRAM | OPI PSRAM |

Monitor Serial em 115200, digite `ajuda`. Esta versão não tem a ponte: para
usar `ponte chave`, grave pelo PlatformIO. O
[modo de gravação](#modo-de-gravação) é o mesmo, e gravar por aqui também
substitui o Xiao Zhi.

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
