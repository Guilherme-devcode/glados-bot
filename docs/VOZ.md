# Voz no robô

O robô capta sua fala, manda à ponte no PC por quadros assinados e toca a resposta. Transcrição e
voz sintética rodam no PC (glados-assistant), sem serviço pago nem chave de API.

**Estado:** o código compila e a lógica é testada no PC. **Nada disto foi testado em placa.**

## 1. Pinos

Já estão no `config.h`, pelo diagrama da LAFVIN para o **Desktop AI Gimbal Robot** (lido em 24/12/2026, seção 1.1
do `PLANO-MELHORIAS.md`):

| Peça | Pinos (GPIO) |
| --- | --- |
| Microfone I2S, canal esquerdo | WS 4, SCK 5, SD 6 |
| Amplificador MAX98357A, alto-falante 8 Ω 1 W | DIN 7, BCLK 15, LRC 16 |
| Volume | UP 40, DOWN 39 |

São peças sem codec: não há nada a configurar por I2C. Se a sua placa for outra e tiver ES8311, ES8388 ou ES7210,
este firmware não serve para ela.

## 2. Ajustar

O áudio vem ligado. Para mudar algo, use `firmware/src/secrets.h` (não vai para o git). Para desligar tudo, defina
os seis pinos `AUDIO_MIC_*_PIN` e `AUDIO_SPK_*_PIN` como `-1`.

| Opção | Padrão | Para quê |
| --- | --- | --- |
| `AUDIO_MIC_DESLOC` | 13 | Ganho do microfone: cada 1 a menos dobra o volume |
| `AUDIO_VOLUME` | 70 | Volume ao ligar, 0 a 100 |
| `AUDIO_MIC_BUFFER`, `AUDIO_SPK_BUFFER` | 16384 | Amostras (potência de 2). 16384 = 1 s = 32 KB de RAM |
| `VOZ_ESCUTA_CONTINUA` | 0 | Ver "Privacidade" |
| `AUDIO_MIC_CANAL_DIREITO`, `AUDIO_I2S_DUPLEX` | 0 | Só para outra placa: `L/R` no 3V3; mic e amplificador no mesmo SCK e WS |

Grave e olhe o Serial. Pino repetido, reservado ou já usado por outra peça desliga o áudio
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

0. UP e DOWN mudam o volume de 10 em 10. Ao religar, volta ao `AUDIO_VOLUME`.
1. **Duplo toque no BOOT.** O Serial diz "pode falar". Você tem 7 s para começar.
2. Fale. O robô fecha o microfone sozinho após 0,9 s de silêncio, ou em 15 s.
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

- O app GLaDOS liga e desliga a escuta contínua, e o robô guarda a escolha. `VOZ_ESCUTA_CONTINUA` é só o valor de fábrica.
- Desligada (padrão): o microfone só é lido depois do duplo toque, e nada sai do robô antes de haver fala.
- Ligada: fica sempre aberto e **toda fala detectada na sala vai para o seu PC**, onde a palavra de ativação é procurada. Fecha em modo reunião.
- O áudio vai assinado, mas **não cifrado**: quem estiver na sua rede Wi-Fi consegue ouvir a captura. Use só em rede de confiança.
- O robô não grava áudio.

## 5. Protocolo

Contrato 5.1 do `PLANO-MELHORIAS.md`. Detalhes fixados na implementação:

- PCM em **little-endian**, 16 kHz, mono. Quadros de 1280 bytes (40 ms); o último pode ser menor, nunca vazio.
- `sessao`: `^[a-z0-9-]{1,16}$`, sorteada a cada fala.
- `voz.inicio` só sai quando a fala começa. Os 600 ms anteriores vão juntos, para não cortar a primeira sílaba.
- Se a ponte cair no meio, não há `voz.fim`: a sessão deve expirar do lado dela.
- Quadro com assinatura, tipo, ordem ou tamanho errado descarta a sessão inteira. O texto da resposta não se perde.
- Buffer do alto-falante cheio: o robô para de ler o WebSocket até abrir espaço, e o TCP segura a ponte. Ideal é a ponte mandar no ritmo da fala, com até ~0,8 s de folga.
- 8 s sem quadro e sem `fala.fim`: sessão encerrada.

Vetor de teste comum com a ponte: `tests/host/vetores/voz.json`.

## 6. Limites

- O detector de voz mede volume, não reconhece voz: palma longa ou TV alta contam como fala.
- Ela não ouve enquanto fala (não há cancelamento de eco).
- Os buffers de áudio usam cerca de 84 KB de RAM.

## 7. Palavra de ativação na placa (ideia, não implementada)

| Opção | Licença (conferida no `LICENSE`) | Observação |
| --- | --- | --- |
| [microWakeWord](https://github.com/kahrendt/microWakeWord) | Apache-2.0 | Permite treinar "GLaDOS" por conta própria. Os modelos prontos e o esforço de treino não foram avaliados |
| [ESP-SR WakeNet](https://github.com/espressif/esp-sr) | "ESPRESSIF MIT", só para produtos Espressif | **Palavra personalizada é serviço pago** da Espressif: não usar |

## Testes

`bash tests/host/run_all.sh` roda tudo sem placa. Para ver o que o detector faz com uma gravação sua
(WAV PCM, 16 kHz, mono, 16 bits), veja o comentário em `tests/host/t_voz.sh`.
