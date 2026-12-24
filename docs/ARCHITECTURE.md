# Arquitetura

```
Serial (você digita)
    |
    v
comandos.cpp — responder()
    |-- controle (modo, olhar, piscar, emocao)   -> eye + gimbal + emotions
    |-- "lembre que..." / nome / "o que sabe"   -> memory (Preferences)
    |-- intenção offline                        -> offline_assistant
    |-- LLM (se configurado + Wi-Fi)            -> llm_client
    +-- fallback                                -> personality.h (frases)
    |
    v
falar() -> Serial + eye.setSpeaking() (pupila dilata)
    +-- emotions.trigger()  -> eyeExpression() + lookBias()
    +-- gimbal.look()       -> servos seguem o olho
```

## Módulos

| Arquivo | Papel |
|---|---|
| `config.h` | Todos os pinos e configurações. Único lugar de pinos. |
| `eye.h/.cpp` | Desenho do olho no SSD1306 128x64, piscada, olhar, expressões. |
| `emotions.h/.cpp` | Humor: valência/excitação, gatilhos, decaimento no tempo. |
| `gimbal.h/.cpp` | Servos pan/tilt, movimento suave, centro ao ligar. |
| `personality.h` | Prompt de sistema + frases originais em pt-BR. |
| `llm_client.h/.cpp` | POST OpenAI-compatível, timeout, erro -> `""` (fallback). |
| `offline_assistant.h/.cpp` | Intenções locais, timer, lembretes, cálculo, clima (stub). |
| `memory.h/.cpp` | Nome, fatos, preferências, afinidade, tópicos — Preferences/NVS. |
| `voice.h` | Serial como interface hoje; TODOs de I2S e Xiao Zhi. |
| `main.cpp` | Só `setup()`/`loop()`: cria os objetos e chama `xxxBegin()`/`xxxTick()`. |
| `app.h` | Estado e funções compartilhados entre os módulos abaixo. |
| `comandos.cpp` | Serial, comandos de controle, NLU e `responder()`. |
| `botao.cpp` | BOOT (tapinha, modo, confirmação da ponte) e gesto. |
| `fala.cpp` | `falar()` e a animação durante a fala. |
| `rotinas.cpp` | Ícones, avisos, marcos, pomodoro, reunião, madrugada, falas sozinha. |
| `ponte_ui.cpp` | Eventos da ponte com o PC viram ícone, emoção e fala. |
| `rede.h/.cpp` | Wi-Fi e NTP. |
| `audio.h/.cpp`, `voz_cliente.h/.cpp` | Ganchos da voz (ainda vazios). |

## Decisões

- **Offline primeiro.** Sem Wi-Fi e sem chave, a assistente funciona
  inteira: hora, timer, piada, cálculo, memória e personalidade.
  O LLM é um upgrade, não um requisito.
- **Falha do LLM é silenciosa.** `llm_client` devolve `""` e o
  `comandos.cpp` cai para o offline. O usuário vê uma resposta, não um
  erro de HTTP.
- **Clima não é inventado.** Sem API de previsão configurada, a
  assistente diz que precisa de internet. Ver `offline_assistant.cpp`.
- **Nada de segredo no código.** Chave e Wi-Fi só em `secrets.h` /
  `config.json`, ambos ignorados pelo git.
- **Xiao Zhi não é substituído.** O firmware original do kit continua
  existindo; este repo é um modo alternativo. A integração com o
  Xiao Zhi é pelo prompt de sistema (`personality.h`), não
  reescrevendo o pipeline de voz — ver `voice.h`.
- **Pinout não confirmado.** O anúncio da LAFVIN não publica o
  pinout. Todos os pinos vivem em `config.h`, com os padrões mais
  comuns (OLED SDA 8 / SCL 9, 0x3C, servos 5 e 6). O manual do kit
  é a fonte final — ver `docs/SETUP.md`.

## Simulador

`simulator/glados_sim.py` replica o mesmo fluxo em Python: offline
-> fallback (sem rede e sem chave; a ponte não é simulada), com as mesmas emoções e
o mesmo formato de memória (JSON em vez de Preferences). Serve para
testar a conversa sem gravar nada no robô.
