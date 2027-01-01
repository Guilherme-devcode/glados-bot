# GLaDOS Assistant — ESP32-S3

Assistente de mesa com a personalidade da GLaDOS, para o kit
**LAFVIN ESP32-S3 Desktop AI Robot / pet eletrônico DIY**.

Rosto = o olho da GLaDOS, desenhado na tela OLED 0,96" (SSD1306,
128x64, monocromática). Personalidade sarcástica em pt-BR, emoções
que mudam com a interação, memória que aprende com você, gimbal
2-DOF que acompanha o olhar, assistente local estilo Alexa quando
não há internet e conversa livre pelo Claude Code no seu PC, com a
assinatura que você já tem. Nenhuma chave de API de IA.

> Este repositório é a versão completa do modo GLaDOS. A primeira
> versão, de um só arquivo, continua em
> `../glados-esp32-firmware/glados_firmware.ino` (fora deste repo).

## Hardware

- Kit LAFVIN ESP32-S3 Desktop AI Gimbal Robot (ESP32-S3 N16R8), Wi-Fi + Bluetooth
- Tela OLED 0,96" SSD1306 128x64 I2C
- Gimbal 2-DOF, 2x servo MG90S
- Sensor de gestos PAJ7620U2 (I2C), microfone I2S, amplificador MAX98357A, LED RGB, bateria 18650
- Assistente original do kit: Xiao Zhi (ver `docs/ARCHITECTURE.md`)

## O que ela faz

| Recurso | Como funciona |
|---|---|
| **Olho** | Um olho grande no OLED, com transições suaves entre os humores (molas + piscada de transição), olhar que desliza e pupila que pulsa ao falar. Ver `firmware/src/eye.*` e `docs/EMOTIONS.md` |
| **Emoções** | NEUTRA, FELIZ, BRAVA, ENTEDIADA, CURIOSA, SONOLENTA, SURPRESA, CARINHOSA, TRISTE, DESCONFIADA, APAIXONADA, TONTA, ASSUSTADA, CONVENCIDA, FESTEIRA, RINDO, MARAVILHADA, DESCOLADA, CHOROSA, ENVERGONHADA, cada uma com rosto próprio, e uma soneca depois de 20 min sem ninguém. O humor decai com o tempo e muda com elogios, insultos, acertos e erros. Ver `docs/EMOTIONS.md` |
| **Personalidade** | Frases originais (nada copiado do roteiro de Portal), por emoção e situação. Editáveis em `data/personality.json`. Ver `docs/PERSONALITY.md` |
| **Conversa e tarefas** | Vão pela ponte para o Claude Code no PC. Sem a ponte, ela responde só o que sabe offline. Ver `docs/PONTE.md` |
| **Celular** | Mensagens e pedidos pelo Tailscale, sem expor nada à internet. Ver `docs/CELULAR.md` no [glados-assistant](https://github.com/Guilherme-devcode/glados-assistant) |
| **Offline (estilo Alexa)** | Hora, data, timer/alarme, lembrete, piada, cálculo, modo, "quem é você", "o que você sabe sobre mim". Tudo sem internet. Clima precisa de internet — diz isso, em vez de inventar. |
| **Aprendizado** | `lembre que...` / `aprenda que...` salva fatos na flash (Preferences), com nome do usuário, preferências, afinidade e contagem de interações. Persiste entre reinícios. Ver `docs/LEARNING.md` |
| **Gimbal** | 16 gestos, postura por humor e movimento de mola; três tamanhos de movimento, ajustados no app. |
| **Voz** | Duplo toque no BOOT e fale; a resposta sai no alto-falante. Precisa da ponte no PC. UP e DOWN mudam o volume. O Serial continua valendo. Ver `docs/VOZ.md` |
| **Modos** | `GLADOS`, `PET` e `WHEATLEY`, sem reflash. Troca por Serial, aceno no sensor de gestos ou segurando BOOT por 2 s. |

## Início rápido

### 1. Placa e pinos

O firmware é feito para o **LAFVIN ESP32-S3 Desktop AI Gimbal Robot**.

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

Antes de gravar:

- Ligue a bateria 18650 (de topo plano) e a chave POWER. Só no USB a placa
  reinicia quando os dois servos mexem juntos.
- Tela apagada: troque `OLED_ADDR` para `0x3D` em `config.h`.
- Para voltar ao firmware de fábrica (Xiao Zhi), veja `docs/SETUP.md`.

### 2. Segredos (Wi-Fi)

```bash
cp config.example.json config.json        # não commite config.json
cp firmware/src/secrets.example.h firmware/src/secrets.h
```

Edite `secrets.h` com seu Wi-Fi. **Nunca** commite `secrets.h` nem
`config.json` — já estão no `.gitignore`. Não há chave de IA: a conversa
vai pela ponte. Sem Wi-Fi, a GLaDOS funciona offline, só com menos conversa.

### 3. Gravar — PlatformIO (recomendado)

```bash
pio run -t upload
pio device monitor -b 115200
```

Placa e bibliotecas já estão no `platformio.ini` (ambiente `lafvin-gimbal`).

### 4. Gravar — Arduino IDE (legado)

> **Legado**: o `.ino` ficou parado no tempo. A ponte com o Claude Code, a voz e as
> melhorias de rede **não** vão para ele. Use o PlatformIO.

A versão de um só arquivo está em
`firmware/arduino-ide/glados_assistant.ino`, e a anterior
em `../glados-esp32-firmware/`. Placa ESP32S3 Dev Module,
bibliotecas Adafruit SSD1306, Adafruit GFX e ESP32Servo.
Ligue **USB CDC On Boot: Enabled** no menu Ferramentas (`docs/SETUP.md`).

### 5. Ver os rostos sem a placa

Abra `simulator/faces_preview.html` no navegador: o OLED 128x64 simulado,
com o mesmo motor do `eye.cpp`, todas as emoções, transições suaves, piscada,
olhar, fala, modo pet e as frases de cada situação.

### 6. Testar sem hardware — simulador

```bash
cd simulator
python3 glados_sim.py
```

O simulador tem as mesmas intenções offline, emoções e aprendizado
(dados em `simulator/glados_memory.json`). Roda sem rede e sem
chave de API. Ver
`simulator/README.md` e `tests/test_offline.py`.

## Comandos (Serial e simulador)

```
ajuda                    lista os comandos
modo glados | modo pet | modo wheatley   troca o modo
olhar esquerda|direita|cima|baixo|centro
piscar                   pisca agora
expressao triste         muda o humor (14; lista em docs/EMOTIONS.md)
demo rostos | soneca     passa por todos os rostos | dorme já
falar                    GLaDOS diz uma frase
voz | voz bipe           estado do áudio | testa o alto-falante
ponte ...                Claude Code no PC (docs/PONTE.md)
que horas sao            hora atual
que dia e hoje           data atual
timer 5 minutos          contagem regressiva (fala quando acaba)
lembrete <texto>         salva um lembrete
lembre que <fato>        aprende um fato sobre você
o que voce sabe sobre mim  recita o que aprendeu
meu nome e <nome>        grava seu nome
quem e voce              apresentação da GLaDOS
me conta uma piada       piada (ruim, de propósito)
quanto e 12 * 8          cálculo simples
emocao                   emoção atual e afinidade
clima                    precisa de internet — ela avisa
```

## Estrutura

```
.
├── README.md
├── LICENSE
├── platformio.ini
├── config.example.json
├── firmware/
│   ├── src/
│   │   ├── main.cpp           setup()/loop(): só chama os módulos
│   │   ├── app.h              estado e funções compartilhados
│   │   ├── comandos.cpp       Serial, controle, NLU e responder()
│   │   ├── botao.cpp          BOOT, UP/DOWN e gestos
│   │   ├── gesto.*, gesto_logic.h  sensor de gestos PAJ7620U2
│   │   ├── fala.*, fala_fila.h  fila de falas, sem travar o loop
│   │   ├── rotinas.cpp        ícones, pomodoro, reunião, madrugada
│   │   ├── ponte_ui.cpp       eventos da ponte viram rosto e fala
│   │   ├── ponte.*, ponte_proto.h  WebSocket assinado com o PC
│   │   ├── rede.*, rede_estado.h   Wi-Fi com reconexão, NTP, watchdog
│   │   ├── http_tarefa.*, tls_raizes.h  HTTPS fora do loop, com certificado conferido
│   │   ├── notifier.*, notify_proto.h   POST /notify assinado
│   │   ├── audio*.*, vad.h, voz_*.*     microfone, alto-falante e sessões de voz
│   │   ├── nlu.h/.cpp         entende frases em português, sem internet
│   │   ├── config.h           TODOS os pinos e configurações
│   │   ├── secrets.example.h  modelo de segredos (copie para secrets.h)
│   │   ├── eye.h/.cpp         olho da GLaDOS no OLED
│   │   ├── emotions.h/.cpp    sistema de emoções
│   │   ├── personality.h      escolha das frases (personality_data.h é gerado)
│   │   ├── offline_assistant.h/.cpp  intenções locais (Alexa-like)
│   │   ├── memory.h/.cpp      aprendizado persistente
│   │   ├── gimbal.h/.cpp      servos do gimbal (gimbal_logic.h: gestos e limites)
│   │   ├── tela_codec.h       a tela comprimida, para o app espelhar
│   │   └── voice.h            palavras de ativação no Serial
│   └── arduino-ide/
│       └── glados_assistant.ino  versão de um só arquivo (Arduino IDE)
├── simulator/
│   ├── glados_sim.py
│   └── README.md
├── tests/                     test_offline.py e host/ (firmware no PC)
├── tools/                     geradores e notificar.py
└── docs/
```

## Licença

MIT — ver `LICENSE`. Bibliotecas e programas de terceiros: `docs/LICENCAS.md`.

## Ícones animados

O olho dá lugar, de vez em quando, a ícones animados (agenda, troféu, PR, sino, foguete…): 35 prontos, extensíveis com um bloco em `data/icons.txt`. Veja [docs/ICONS.md](docs/ICONS.md).

## Funções

Pomodoro, modo reunião, tapinha, servos expressivos, jogos, clima e painel de dev: veja [docs/FEATURES.md](docs/FEATURES.md).


## Entende frases sem internet
Timers com rótulo, lembretes agendados, contas, conversões, jogos, memória e controle do robô, em português livre. Veja [docs/NLU.md](docs/NLU.md).

## Ponte com o Claude Code no PC

A GLaDOS pode pedir tarefas ao Claude Code no seu PC (rodar testes, responder sobre o código,
corrigir testes com confirmação no botão, guardar lembretes e notas), sem API key, pela ponte do repositório
[glados-assistant](https://github.com/Guilherme-devcode/glados-assistant). Veja
[docs/PONTE.md](docs/PONTE.md).
