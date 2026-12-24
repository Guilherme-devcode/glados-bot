# Pedidos da frente D (rosto e personalidade) para a integração

`eye.*` não inclui `audio.h`: a ligação é toda aqui.

## 1. `main.cpp`, `rostoTick()`: nível do som

```cpp
static void rostoTick(unsigned long agora) {
  emotions.tick(agora);
  // O humor pode mudar sozinho (tédio, esfriar): o rosto acompanha, suave.
  eye.setExpression(emotions.eyeExpression());
  eye.setAudioLevel(audioNivel());   // <- novo, antes do eye.tick()
  eye.tick(agora);
```

Pode chamar sempre, mesmo sem áudio. "Sem áudio" e "nível 0" são casos diferentes:

| Situação | FALANDO mostra |
| --- | --- |
| Ninguém chamou `setAudioLevel` nos últimos 300 ms, ou valor negativo/NaN | pulso sintético (o de antes) |
| Chamado, mas nenhum som acima de 0,02 desde o começo da fala | pulso sintético |
| Já houve som nesta fala | o nível; 0 é pausa e a pupila descansa |
| 1,5 s seguidos de silêncio | volta ao sintético |

## 2. `fala.cpp`, `animarPor()`: o mesmo durante a espera

Esse laço chama `eye.tick()` sem passar pelo `rostoTick()`. Inclua `audio.h` e:

```cpp
    eye.setAudioLevel(audioNivel());   // <- novo
    eye.tick(agora);
```

`falar()` não muda: `setSpeaking(true/false)` cobre a atividade de fundo e a devolve
depois, então "Consultando o PC..." no meio de PENSANDO volta a PENSANDO.
Com áudio de verdade, ligue `setSpeaking(true)` no primeiro quadro tocado e `false`
quando o buffer esvaziar.

## 3. `ponte_ui.cpp`: PENSANDO entre ACEITA e FIM/ERRO

```cpp
static String faseMostrada;   // <- novo, no escopo do arquivo

    case PonteEventoTipo::DESCONECTADA:
      eye.setActivity(EyeActivity::NENHUMA);   // <- novo: não fica girando para sempre
      Serial.println(F("Ponte desconectada. Tentando de novo a cada 5 s."));
      break;
    case PonteEventoTipo::ACEITA:
      eye.setActivity(EyeActivity::PENSANDO);  // <- novo
      faseMostrada = "";
      mostrarIcone("engrenagem", "TAREFA");
      break;
    case PonteEventoTipo::PROGRESSO:
      eye.setActivity(EyeActivity::PENSANDO);  // <- novo: volta a girar depois do botão
      // Ícone só quando a fase muda; senão ele cobriria o arco o tempo todo.
      if (ev.texto != faseMostrada && !eye.iconActive()) {
        faseMostrada = ev.texto;
        String f = ev.texto; f.toUpperCase(); mostrarIcone(ev.icone.c_str(), f);
      }
      break;
    case PonteEventoTipo::CONFIRMAR:
      eye.setActivity(EyeActivity::NENHUMA);   // <- novo: agora quem pensa é ele
      // ... resto igual
    case PonteEventoTipo::FIM:
      eye.setActivity(EyeActivity::NENHUMA);   // <- novo, antes de falar()
      // ... resto igual
    case PonteEventoTipo::ERRO:
      eye.setActivity(EyeActivity::NENHUMA);   // <- novo, antes de falar()
      // ... resto igual
```

## 4. Sessão de voz (`voz_cliente.cpp`, frente B)

```cpp
eye.setActivity(EyeActivity::OUVINDO);    // ao mandar voz.inicio
eye.setActivity(EyeActivity::PENSANDO);   // ao mandar voz.fim
eye.setActivity(EyeActivity::NENHUMA);    // sessão cancelada, descartada ou sem texto
```

Frases novas para essa hora (bancos já gerados):

```cpp
Serial.println(GLADOS_DIZ(G_OUVINDO));    // só tela/Serial: em voz alta entraria no microfone
falar(GLADOS_DIZ(G_PENSANDO));            // opcional, se a resposta passar de uns 4 s
falar(GLADOS_DIZ(G_NAO_ENTENDI_AUDIO));   // voz.texto vazio
```

## 5. Espera com tom "Wheatley" (opcional, desligado)

Em `comandos.cpp`, no pedido de `conversa` à ponte, troque
`falar(GLADOS_DIZ(G_PONTE_PENSANDO));` por `falar(gladosEspera());`.
Nada muda enquanto `GLADOS_ESPERA_WHEATLEY` for 0. Para ligar:
`#define GLADOS_ESPERA_WHEATLEY 1` em `config.h`, ou `-DGLADOS_ESPERA_WHEATLEY=1` nas
`build_flags`. Só para espera: nunca use `G_ESPERA_WHEATLEY` em FIM ou ERRO.

## 6. Textos sobre LLM fora dos arquivos da frente D

O simulador não usa mais `OPENAI_API_KEY`. Ainda citam o LLM direto: `README.md`
(linhas da tabela, segredos e árvore), `docs/ARCHITECTURE.md`, `docs/SETUP.md`, `docs/NLU.md`,
`docs/LEARNING.md`, `config.example.json`, `firmware/arduino-ide/glados_assistant.ino`,
`config.h`, `secrets.example.h`, `rede.cpp` e `comandos.cpp`. Saem junto com o
`llm_client.*` (frente A). Depois disso `gladosBuildPrompt()` e `G_PROMPT_SISTEMA` ficam
sem uso e podem sair também.
