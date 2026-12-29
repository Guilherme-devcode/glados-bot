# Arquitetura

```
Serial ─┐                         BOOT (toque.h) ─ duplo toque ─► voz_cliente ─ quadros assinados ─┐
        v                                                                                          v
comandos.cpp — responder()                                                                     ponte.cpp ◄─► PC
    |-- controle (modo, olhar, piscar, emocao)   -> eye + gimbal + emotions                        |
    |-- NLU local (nlu.cpp)                      -> timers, contas, jogos, memória, clima          |
    |-- conversa livre                           -> ação `conversa` da ponte ──────────────────────┤
    +-- sem ponte                                -> offline_assistant + frases                     |
    |                                                                                              v
    v                                                                        ponte_ui.cpp (ícone, emoção, fala)
fala.cpp: fila -> Serial + olho + áudio, sem travar o loop  <──────────────────────────────────────┘
```

Tarefas FreeRTOS: `loop()` (rosto, ponte, comandos), uma para HTTPS (`http_tarefa`), uma para o
microfone e uma para o alto-falante. Só trocam dados por filas ou buffers de tamanho fixo.

## Módulos

| Arquivo | Papel |
|---|---|
| `config.h` | Todos os pinos e configurações. Único lugar de pinos. |
| `eye.h/.cpp` | Desenho do olho no SSD1306 128x64, piscada, olhar, expressões. |
| `emotions.h/.cpp` | Humor: valência/excitação, gatilhos, decaimento no tempo. |
| `gimbal.h/.cpp`, `gimbal_logic.h` | Servos pan/tilt. A lógica pura soma olhar, postura, gesto e fala, com mola e limite de velocidade; também detecta o barulho súbito. |
| `tela_codec.h` | Comprime o quadro do OLED (diferença para o anterior) para o app. |
| `personality.h` | Escolhe as frases originais em pt-BR (`personality_data.h`, gerado). |
| `nlu.h/.cpp` | Frase livre em português -> intenção com parâmetros, sem rede. |
| `offline_assistant.h/.cpp` | Intenções locais, timer, lembretes, cálculo. |
| `memory.h/.cpp` | Nome, fatos, preferências, afinidade, tópicos — Preferences/NVS. |
| `voice.h` | Palavras de ativação digitadas no Serial. |
| `main.cpp` | Só `setup()`/`loop()`: cria os objetos e chama `xxxBegin()`/`xxxTick()`. |
| `app.h` | Estado e funções compartilhados entre os módulos abaixo. |
| `comandos.cpp` | Serial, comandos de controle, NLU e `responder()`. |
| `botao.cpp` | BOOT (tapinha, voz, modo, confirmação da ponte), UP/DOWN (volume) e gestos. |
| `gesto.h/.cpp`, `gesto_logic.h` | Sensor PAJ7620U2. Gesto nunca aprova tarefa. |
| `fala.h/.cpp`, `fala_fila.h` | `falar()` põe numa fila por prioridade; o áudio da ponte se junta à fala da vez. |
| `toque.h` | Toque, duplo toque e segurar 2 s. Duplo toque nunca aprova. |
| `rotinas.cpp` | Ícones, avisos, marcos, pomodoro, reunião, madrugada, falas sozinha. |
| `ponte.h/.cpp`, `ponte_proto.h` | WebSocket, mDNS, NVS e assinatura das mensagens. |
| `ponte_ui.cpp` | Eventos da ponte com o PC viram ícone, emoção e fala; LED âmbar enquanto um plano espera. |
| `rede.h/.cpp`, `rede_estado.h` | Wi-Fi assíncrono com espera crescente, NTP e watchdog. |
| `http_tarefa.h/.cpp`, `http_resposta.h` | HTTPS de saída fora do loop; leitura das respostas. |
| `tls_raizes.h` | Confere a cadeia TLS contra as raízes embutidas. |
| `notifier.h/.cpp`, `notify_proto.h` | `POST /notify` assinado. |
| `weather.h/.cpp` | Clima do Open-Meteo, com cache de 15 min. |
| `audio.h/.cpp`, `audio_buffer.h`, `audio_pinos.h` | I2S, buffers circulares e conferência dos pinos. |
| `vad.h`, `voz_proto.h`, `voz_sessao.h`, `voz_cliente.h/.cpp` | Detector de fala, quadros assinados e sessões de voz. |

Os `.h` de lógica pura não usam Arduino e são testados no PC (`tests/host/run_all.sh`).

## Decisões

- **Offline primeiro.** Sem Wi-Fi e sem chave, a assistente funciona
  inteira: hora, timer, piada, cálculo, memória e personalidade.
  A conversa pelo PC é um upgrade, não um requisito.
- **Sem chave de IA no robô.** Quem fala com o Claude é a ponte, no PC, com o
  login da assinatura. O robô só manda nome de ação e texto, assinados.
- **O loop não espera rede nem fala.** HTTPS e áudio têm tarefa própria. As
  exceções são a busca mDNS da ponte (~3 s) e a conexão TCP com ela.
- **Clima não é inventado.** Sem internet, ela diz isso.
- **Nada de segredo no código.** Wi-Fi só em `secrets.h` /
  `config.json`, ambos ignorados pelo git; a
  chave da ponte fica na NVS.
- **Xiao Zhi não é substituído.** O firmware original do kit continua
  existindo; este repo é um modo alternativo, com voz própria (`docs/VOZ.md`).
- **Pinos num lugar só.** `config.h`, pelo diagrama da LAFVIN. Endereço da tela e
  sentido dos servos não são publicados: confira na placa (`docs/SETUP.md`).

## Simulador

`simulator/glados_sim.py` replica o mesmo fluxo em Python: offline
-> fallback (sem rede e sem chave; a ponte não é simulada), com as mesmas emoções e
o mesmo formato de memória (JSON em vez de Preferences). Serve para
testar a conversa sem gravar nada no robô.
