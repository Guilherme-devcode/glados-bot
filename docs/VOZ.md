# Voz no robô

O robô capta sua fala, manda à ponte no PC por quadros assinados e toca a resposta. Transcrição e
voz sintética rodam no PC (glados-assistant), sem serviço pago nem chave de API.

**Estado:** o código compila e a lógica é testada no PC. **Nada disto foi testado em placa.** O áudio
vem desligado porque os pinos do seu kit não foram confirmados. Desligado, o resto do robô funciona igual.

## 1. Descobrir os pinos

Não achei os pinos do **robô de mesa** (OLED 0,96" + 2 servos) publicados em lugar nenhum. O que
existe, lido em 24/12/2026:

| Fonte | Peças | Mic SCK / WS / SD | Alto-falante BCLK / LRC / DIN | Serve aqui? |
| --- | --- | --- | --- | --- |
| [`lafvintech/LAFVIN-AI-Chatbot`](https://github.com/lafvintech/LAFVIN-AI-Chatbot), branch `src`, placa `lafvin-aichatbot` | **LAFVIN oficial, mas outro kit** (LCD e câmera). Codecs ES8311 e ES7210 | 14 / 13 / 12, MCLK 38 | 14 / 13 / 45 | Não: esses codecs precisam ser configurados por I2C (SDA 1, SCL 2), e este firmware não faz isso |
| [`78/xiaozhi-esp32`](https://github.com/78/xiaozhi-esp32), `bread-compact-wifi` | OLED | 5 / 4 / 6 | 15 / 16 / 7 | **Não confirmado.** Usa 5 e 6, os dos servos no `config.h` |
| idem, `bread-compact-wifi-s3cam` | LCD e câmera | 2 / 1 / 42 | 40 / 41 / 39 | **Não confirmado.** Não bate com nada do `config.h` |
| idem, `wksmart/wk-esp32s3-dev` | OLED opcional no SDA 8 | 42 / 40 / 41 | 47 / 48 / 21 | **Não confirmado.** Não bate com nada do `config.h` |
| idem, `electron-bot` | LCD e servos | 42 / 40 / 41 | 18 / 8 / 17 | **Não confirmado.** Usa 8, o SDA do OLED |

O repositório `78/xiaozhi-esp32` (commit `193affc`) não tem nenhuma placa LAFVIN.

Como confirmar, sem adivinhar:

1. Procure no manual do kit ou na serigrafia da placa. O módulo de microfone costuma trazer
   `SCK`, `WS`, `SD`, `L/R`; o do amplificador, `BCLK`, `LRC`, `DIN`.
2. Siga os fios até o número do GPIO no ESP32-S3.
3. Leia o nome dos chips. Se for **ES8311, ES8388 ou ES7210**, pare: é codec, e só acertar os pinos não basta.
4. Se OLED ou servos também estiverem em outros GPIOs, corrija-os no `config.h`.

## 2. Ligar

Em `firmware/src/secrets.h` (não vai para o git). Troque os `X` pelos GPIOs que você conferiu:

```cpp
#define AUDIO_MIC_SCK_PIN  X
#define AUDIO_MIC_WS_PIN   X
#define AUDIO_MIC_SD_PIN   X
#define AUDIO_SPK_BCLK_PIN X
#define AUDIO_SPK_LRC_PIN  X
#define AUDIO_SPK_DIN_PIN  X
```

| Opção | Padrão | Para quê |
| --- | --- | --- |
| `AUDIO_I2S_DUPLEX` | 0 | 1 se microfone e amplificador dividem SCK e WS. Usa `MIC_SCK`, `MIC_WS`, `MIC_SD` e `SPK_DIN` |
| `AUDIO_MIC_CANAL_DIREITO` | 0 | 1 se o `L/R` do microfone está no 3V3 |
| `AUDIO_MIC_DESLOC` | 13 | Ganho do microfone: cada 1 a menos dobra o volume |
| `AUDIO_VOLUME` | 70 | Alto-falante, 0 a 100 |
| `AUDIO_MIC_BUFFER`, `AUDIO_SPK_BUFFER` | 16384 | Amostras (potência de 2). 16384 = 1 s = 32 KB de RAM |
| `VOZ_ESCUTA_CONTINUA` | 0 | Ver "Privacidade" |

Grave e olhe o Serial. Pino repetido, reservado ou já usado por OLED, servo ou BOOT desliga o áudio
com aviso, em vez de brigar com a outra peça.

| Mensagem | O que fazer |
| --- | --- |
| `Audio: desligado (pinos I2S em -1...)` | Falta definir os três pinos de cada módulo |
| `Audio: desligado. Conflito no GPIO N` | Troque o GPIO N |
| `microfone ok, alto-falante ok` | O driver subiu. Não prova que os fios estão certos |
| `voz bipe` sem som | Confira BCLK, LRC, DIN, alimentação do amplificador |
| `nao ouvi nada (pico 0...)` | Pino errado ou canal trocado: tente `AUDIO_MIC_CANAL_DIREITO 1` |
| `nao ouvi nada (pico 80...)` | O microfone vive, mas baixo: diminua `AUDIO_MIC_DESLOC` |

## 3. Usar

1. **Duplo toque no BOOT.** O Serial diz "pode falar". Você tem 7 s para começar.
2. Fale. O robô fecha o microfone sozinho após 0,7 s de silêncio, ou em 15 s.
3. Outro duplo toque enquanto fala = "terminei". Antes de falar = desistir.
4. Duplo toque enquanto ela fala: ela se cala e escuta.

Com um plano esperando aprovação, duplo toque não faz nada. Aprovar é só **segurar 2 s**, e o aperto
precisa começar depois que o plano apareceu.

No Serial: `voz` mostra o estado; `voz bipe` testa o alto-falante. Não há comando para abrir o
microfone pelo Serial, porque um programa no PC poderia usá-lo.

### Falas na tela e no alto-falante

`falar()` não trava mais o robô. As falas entram numa fila de 6:

- Com áudio da ponte, a fala dura o áudio. Sem áudio, dura conforme o texto (1,2 a 12 s), ou 1,2 s se já houver outra esperando.
- Um plano esperando o botão passa na frente e corta uma fala comum.
- Fila cheia: sai a mais velha da menor prioridade. O texto dela aparece no Serial com `(sem tempo de falar)`.
- Texto e áudio chegam por mensagens separadas. O áudio se junta à fala que estiver na vez; se atrasar, o olho volta a falar quando ele chegar.
- Em modo reunião, o áudio da ponte não toca: fica só o texto.

## 4. Privacidade

- Padrão (`VOZ_ESCUTA_CONTINUA 0`): o microfone só é lido depois do duplo toque, e nada sai do robô antes de haver fala.
- Com `1`: fica sempre aberto e **toda fala detectada na sala vai para o seu PC**, onde a palavra de ativação é procurada. Fecha em modo reunião.
- O áudio vai assinado, mas **não cifrado**: quem estiver na sua rede Wi-Fi consegue ouvir a captura. Use só em rede de confiança.
- O robô não grava áudio.

## 5. Protocolo

Contrato 5.1 do `PLANO-MELHORIAS.md`. Detalhes fixados na implementação:

- PCM em **little-endian**, 16 kHz, mono. Quadros de 1280 bytes (40 ms); o último pode ser menor, nunca vazio.
- `sessao`: `^[a-z0-9-]{1,16}$`, sorteada a cada fala.
- `voz.inicio` só sai quando a fala começa. Os 320 ms anteriores vão juntos, para não cortar a primeira sílaba.
- Se a ponte cair no meio, não há `voz.fim`: a sessão deve expirar do lado dela.
- Quadro com assinatura, tipo, ordem ou tamanho errado descarta a sessão inteira. O texto da resposta não se perde.
- Buffer do alto-falante cheio: o robô para de ler o WebSocket até abrir espaço, e o TCP segura a ponte. Ideal é a ponte mandar no ritmo da fala, com até ~0,8 s de folga.
- 8 s sem quadro e sem `fala.fim`: sessão encerrada.

Vetor de teste comum com a ponte: `tests/host/vetores/voz.json`.

## 6. Limites

- O detector de voz mede volume, não reconhece voz: palma longa ou TV alta contam como fala.
- Ela não ouve enquanto fala (não há cancelamento de eco).
- Com áudio ligado, os buffers usam cerca de 84 KB de RAM a mais.

## 7. Palavra de ativação na placa (ideia, não implementada)

| Opção | Licença (conferida no `LICENSE`) | Observação |
| --- | --- | --- |
| [microWakeWord](https://github.com/kahrendt/microWakeWord) | Apache-2.0 | Permite treinar "GLaDOS" por conta própria. Os modelos prontos e o esforço de treino não foram avaliados |
| [ESP-SR WakeNet](https://github.com/espressif/esp-sr) | "ESPRESSIF MIT", só para produtos Espressif | **Palavra personalizada é serviço pago** da Espressif: não usar |

## Testes

`bash tests/host/run_all.sh` roda tudo sem placa. Para ver o que o detector faz com uma gravação sua
(WAV PCM, 16 kHz, mono, 16 bits), veja o comentário em `tests/host/t_voz.sh`.
