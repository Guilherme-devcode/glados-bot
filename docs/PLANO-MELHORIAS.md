# Plano de melhorias da GLaDOS (para o Claude Code executar em swarm)

Este arquivo é o roteiro para uma sessão do Claude Code no PC do Guilherme melhorar **todas as
áreas** da avaliação do firmware, com subagentes trabalhando em paralelo. Ele parte do estado dos
dois PRs em rascunho da ponte:

- glados-bot `feat/ponte-claude` (PR #1): cliente da ponte, botão de confirmação, `src_dir` corrigido, CI.
- glados-assistant `feat/ponte-claude` (PR #1): ponte Node que roda `claude -p` com o login da assinatura.

Meta: a GLaDOS vira assistente pessoal completo, com **voz**, falando com o Claude Code no PC e
recebendo mensagens do **celular** por Cloudflare Tunnel. **Nada pago além da assinatura do Claude.**

---

## 1. Regras para a sessão (valem para todos os subagentes)

1. **Nunca faça merge na `main`** de nenhum repositório. Cada frente trabalha numa branch própria
   criada a partir de `feat/ponte-claude` e abre **PR em rascunho com base `feat/ponte-claude`**.
   Nomes: `frente/<letra>-<assunto>` (ex.: `frente/a-rede`).
2. **Nada pago e nenhuma API key de IA.** O "cérebro" é sempre o `claude -p` da ponte, com o login
   da assinatura. Voz, wake word, túnel e app do celular usam só software gratuito e local.
   Se algo exigir cartão, conta paga ou chave de API, pare e registre como pendência para o Guilherme.
3. **Licenças aceitas**: MIT, Apache-2.0, BSD, MPL-2.0. GPL só como **programa separado** chamado
   pela ponte (não linkado nem copiado para os repositórios). Modelos com licença não comercial
   (ex.: CC BY-NC) só para uso pessoal e anotados no `docs/LICENCAS.md`. Confira o `LICENSE` e o
   cartão de cada modelo antes de usar; não confie neste plano para isso.
4. **Dono de arquivo**: cada frente só altera os arquivos da sua linha na tabela da seção 4.
   Precisa mexer em arquivo de outra frente? Escreva o pedido em `docs/pedidos/<frente>.md`
   no seu PR e siga sem ele; a integração (onda 2) resolve.
5. **Contratos primeiro**: os formatos da seção 5 são fixos. Mudou um contrato? Só na onda 2.
6. **Segurança não regride**: HMAC em toda mensagem, lista fechada de ações, `dontAsk`,
   aprovação de ação destrutiva só no botão do robô (ou no celular com TOTP, seção 3F). Nenhuma
   rota de rede sem autenticação. Nada de `bypassPermissions`.
7. **Pronto = testes passando + CI verde no PR + critério da frente cumprido**. Sem pular,
   desligar ou "quarentenar" teste.
8. Personagens GLaDOS e Wheatley são da Valve: falas sempre originais, e **não clonar a voz dos jogos**.

### Como rodar o swarm

```text
Sessão principal (coordenadora):
  1. Ler este arquivo, docs/PONTE.md e o README do glados-assistant.
  2. Fazer a ONDA 0 sozinha (seção 2) e abrir o PR dela.
  3. Na ONDA 1, iniciar um subagente por frente, cada um num git worktree próprio
     (Agent com isolation "worktree"), com o texto da frente (seção 3) como brief.
  4. Acompanhar os PRs em rascunho; não fazer merge.
  5. Na ONDA 2, integrar (seção 6) numa branch frente/z-integracao.
```

---

## 1.1 Hardware confirmado (LAFVIN ESP32-S3 Desktop AI Gimbal Robot)

Fonte: diagrama de componentes e de ligação no repositório público `lafvintech/LAFVIN-Desktop-AI-Gimbal-Robot`
(`docs/source/_static/Introduction/1.component.png` e `13.wiring.png`), lido em 24/12/2026. Já aplicado em
`firmware/src/config.h` na branch `frente/hardware-lafvin` (PR em rascunho para `feat/ponte-claude`). As frentes
partem da `feat/ponte-claude` **depois** desse PR entrar nela.

| Peça | Pinos (GPIO) | Estado no firmware |
| --- | --- | --- |
| Módulo ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM) | — | `platformio.ini`, ambiente `lafvin-gimbal` |
| Tela SSD1306 0,96" I2C | SDA 13, SCL 14 | Em uso, 400 kHz |
| Sensor de gestos PAJ7620U2 | I2C próprio (Wire1): SDA 41, SCL 42 | Em uso (`gesto.*`); nunca aprova tarefa |
| Servo horizontal / vertical | 11 / 12 | Em uso |
| Microfone I2S | WS 4, SCK 5, SD 6, canal esquerdo | Só definido (frente B) |
| Amplificador MAX98357A | DIN 7, BCLK 15, LRC 16 | Só definido (frente B) |
| Botões | BOOT 0, UP 40, DOWN 39 | BOOT em uso; UP/DOWN livres |
| LED RGB WS2812 | 48 | Âmbar piscando enquanto um plano espera o BOOT |
| Alimentação | Bateria 18650 + USB-C 5 V/2 A | Servos exigem a bateria |

Não publicado: endereço I2C da tela (padrão `0x3C`) e o sentido de giro dos servos. O firmware de fábrica é o
Xiao Zhi da LAFVIN ("xiaozhi_gimbal" 2.2.6), só em binário; voltar a ele está em `docs/SETUP.md`.

## 2. Onda 0 (sequencial, 1 agente): abrir espaço para o paralelo

Hoje quase tudo passa pelo `firmware/src/main.cpp` (800 linhas). Sem fatiar, as frentes brigam pelo
mesmo arquivo.

| Item | O que fazer |
| --- | --- |
| Fatiar o `main.cpp` | Mover para arquivos próprios, sem mudar comportamento: `comandos.cpp` (Serial e `processarControle`), `botao.cpp` (BOOT, UP/DOWN, gestos e confirmação da ponte), `ponte_ui.cpp` (`tratarPonte` e o LED RGB de espera), `fala.cpp` (`falar`, `animarPor`), `rotinas.cpp` (pomodoro, reunião, madrugada, ícones ambientes). `main.cpp` fica com `setup()`/`loop()` chamando `xxxBegin()`/`xxxTick()` |
| Ganchos vazios | Criar `rede.h/.cpp` (`redeBegin`, `redeTick`), `audio.h/.cpp` (`audioBegin`, `audioTick`) e `voz_cliente.h/.cpp` com funções vazias já chamadas no loop, para as frentes A e B só preencherem |
| `.ino` do Arduino IDE | Marcar como legado no README (a ponte e a voz não vão para ele) |

**Pronto quando**: `pio run` verde, `bash tests/host/run_all.sh` e `pytest` verdes, e o comportamento
pelo Serial é o mesmo de antes (roteiro: `ajuda`, `que horas sao`, `timer 1 minuto`, `ponte`, `icone ok`).

---

## 3. Onda 1: frentes em paralelo

Notas atuais e alvo (da avaliação de 24/12/2026):

| Área | Hoje | Alvo | Frentes |
| --- | --- | --- | --- |
| Áudio e voz | 1 | 7 | B, C |
| Rede e comunicação | 4 | 8 | A, F |
| Robustez | 4 | 8 | A, B |
| Segurança | 4 | 8 | A, F |
| Arquitetura | 7 | 8 | Onda 0 |
| Qualidade e testes | 7 | 9 | todas + G |
| Rosto e animações | 8 | 9 | D |
| Personalidade | 8 | 9 | D, E |

Os 9 problemas da avaliação:

| # | Problema | Situação / frente |
| --- | --- | --- |
| 1 | `src_dir` no lugar errado | Resolvido no PR #1 (e plataforma fixada em espressif32 6.10.0) |
| 2 | LLM trava o loop até 15 s | A (rede assíncrona) e remoção do cliente da OpenAI |
| 3 | Wi-Fi sem reconexão | A |
| 4 | TLS sem verificação | A |
| 5 | `/notify` em HTTP com token na URL | A |
| 6 | Cliente de LLM com API key da OpenAI | A remove; a conversa já vai pela ponte |
| 7 | `falar()` bloqueia 1,2 s | B (fala não bloqueante, junto com o áudio) |
| 8 | Sem watchdog, muito `String` | A |
| 9 | Sem CI | Resolvido no PR #1; G amplia |

### Frente A — Rede, robustez e segurança HTTP do firmware (glados-bot)

- Máquina de estados de Wi-Fi em `rede.cpp`: reconexão com espera crescente (1, 2, 4… até 60 s), NTP de novo ao reconectar.
- Tarefa FreeRTOS para HTTP (`notifier`, `weather`) com fila de pedidos e respostas; o loop nunca espera rede.
- TLS com o bundle de CAs do core (`setCACertBundle`) em todo cliente HTTPS; remover `setInsecure()`.
- `/notify`: só POST, assinatura HMAC no cabeçalho (mesma chave e texto assinado da ponte), relógio de 30 s, nonce único; GET responde 405.
- Remover `llm_client.*` e as chaves `LLM_*` de `secrets.example.h`/`config.example.json`; o caminho de conversa é a ponte.
- Watchdog (`esp_task_wdt`) de 10 s no loop e na tarefa de rede; buffers fixos onde há `String` em laço quente.
- **Arquivos**: `rede.*`, `notifier.*`, `weather.*`, `llm_client.*` (remover), `config.h` (seção rede), `secrets.example.h`, `config.example.json`, `docs/SETUP.md`.
- **Testes**: teste de PC da máquina de estados de Wi-Fi e do verificador de `/notify` (com o vetor `ponte_proto`); `pio run`.
- **Pronto quando**: `grep -r setInsecure firmware/src` vazio; nenhuma chamada HTTP no `loop()`; teste mostra `/notify` recusando GET, HMAC errado e replay.

### Frente B — Voz no robô (glados-bot)

Hardware **confirmado** (diagrama da LAFVIN, 24/12/2026; pinos já em `config.h`, seção áudio):

| Peça | Pinos (GPIO) | Observação |
| --- | --- | --- |
| Microfone digital I2S | WS 4, SCK 5, SD 6 | Pino LR no GND: ler o **canal esquerdo** |
| Amplificador MAX98357A | DIN 7, BCLK 15, LRC 16 | Alto-falante 8 Ω 1 W |
| Botões UP / DOWN | 40 / 39 | Livres: usar para volume (+/−) |
| PSRAM | 8 MB octal (módulo N16R8) | Cabe buffer de áudio e modelo de wake word |

O mic e o amplificador são **dois periféricos I2S separados** (I2S0 para o mic, I2S1 para o amplificador).
O core Arduino 2.0.17 (plataforma fixada em 6.10.0) usa o driver I2S antigo (`driver/i2s.h`). O firmware de
fábrica (Xiao Zhi, ESP-IDF 5.5.3) usa ESP-SR WakeNet9 para o "Hi, ESP"; o código da placa dele não é público,
então não há o que copiar além dos pinos.

- `audio.cpp`: captura I2S 16 kHz, 16 bits, mono, em tarefa própria com buffer circular; reprodução I2S do áudio que a ponte manda.
- Detecção de voz (VAD) simples por energia na placa; envia áudio à ponte só entre início e fim de fala.
- Gatilho de escuta em 3 degraus, todos gratuitos:
  1. **Aperto-para-falar**: duplo toque no BOOT começa a ouvir (não conflita com o segurar 2 s).
  2. **Wake word no PC** (frente C) com openWakeWord: o robô manda áudio contínuo só se `voz.escuta_continua` estiver ligada.
  3. **Wake word na placa** (opcional): microWakeWord (Apache-2.0, roda em ESP32-S3) ou ESP-SR WakeNet da Espressif (confirmar a licença no `LICENSE` do esp-sr; a palavra personalizada da Espressif pode ser serviço pago, então não usar). Treino da palavra "GLaDOS" só com ferramentas gratuitas.
- `falar()` não bloqueante: texto na tela/Serial e áudio tocando em paralelo, olho animando (problema 7).
- Nível do áudio exposto para a boca/pupila do olho (`audioNivel()`), consumido pela frente D.
- **Arquivos**: `audio.*`, `voz_cliente.*`, `voice.h`, `fala.cpp`, `config.h` (seção áudio).
- **Testes**: teste de PC do VAD com WAVs sintéticos (silêncio, tom, fala gravada), do empacotamento dos quadros do contrato 5.1 e do HMAC por quadro.
- **Pronto quando**: na placa, falar perto do mic gera quadros assinados que a frente C aceita (pode testar contra um servidor falso que só confere HMAC e conta quadros), e o robô toca um WAV recebido.

### Frente C — Voz no PC (glados-assistant)

- `ponte/src/voz/`: recebe os quadros do contrato 5.1, confere HMAC e sequência, junta e transcreve.
- STT: **whisper.cpp** (MIT) com modelo `small` ou `base` multilíngue em português; alternativa faster-whisper. VAD no PC com Silero VAD (confirmar licença).
- Wake word no PC: **openWakeWord** (código Apache-2.0; os modelos prontos têm licença não comercial, ok para uso pessoal; treinar "GLaDOS" com o notebook gratuito do projeto).
- Texto reconhecido vira pedido: ação `conversa` por padrão; frases do tipo "roda os testes do painel" viram a ação certa por uma tabela de padrões **na ponte** (nunca o Claude escolhendo ação com mais poder).
- TTS: **Piper** chamado como programa (o `piper1-gpl` é GPL, então processo separado; vozes `pt_BR` do `rhasspy/piper-voices`, conferir o `MODEL_CARD` de cada voz). Efeito "robótico" próprio com filtros do `ffmpeg`/`sox` (pitch, chorus, leve ring modulation), **sem imitar a voz do jogo**.
- Devolve áudio ao robô pelo contrato 5.1 e também o texto, para a tela.
- **Arquivos**: `ponte/src/voz/**`, `ponte/config/voz.example.json`, `ponte/src/config-voz.ts`, `ponte/test/voz*.test.ts`, `docs/VOZ.md` (no glados-assistant).
- **Testes**: transcrição de WAVs de teste (frase conhecida → texto esperado com tolerância), HMAC e ordem dos quadros, TTS gera WAV não vazio, wake word dispara num WAV com a palavra e não num sem.
- **Pronto quando**: `npm test` verde, e o roteiro "WAV de pergunta → texto → `claude -p` (falso nos testes) → WAV de resposta" passa de ponta a ponta.

### Frente D — Rosto e personalidade (glados-bot + persona da ponte)

- Estados novos do olho: **ouvindo** (pupila acompanha `audioNivel()`), **pensando** (anel girando enquanto a ponte trabalha), **falando** (pulso pelo nível do áudio de saída).
- Transições entre esses estados com o mesmo motor de molas do `eye.cpp`; prévia no `faces_preview.html`.
- Personalidade: unificar o tom do `data/personality.json` e do `ponte/persona/glados.md`; modo opcional "Wheatley" só para espera e conversa, nunca para relatar resultado de tarefa (ver o doc de avaliação).
- **Arquivos**: `eye.*`, `emotions.*`, `icons*`, `data/personality.json`, `data/icons.txt`, `tools/gen_*.py`, `simulator/**`, e no glados-assistant `ponte/persona/**`.
- **Testes**: teste de PC do olho imprimindo quadros dos estados novos; `tools/gen_personality.py --check`; pytest.
- **Pronto quando**: prévia mostra os 3 estados e as transições; testes verdes.

### Frente E — Assistente pessoal na ponte (glados-assistant)

"Fazer tudo com ela", sempre por ações da lista e sem nada pago:

| Ação nova | O que faz | Botão |
| --- | --- | --- |
| `lembrete` | Guarda lembrete com hora em arquivo local da ponte e avisa o robô na hora | não |
| `nota` | Anota texto num arquivo Markdown seu (pasta configurada) | não |
| `resumo-do-dia` | Resume commits do dia, PRs abertos (`gh` só leitura) e lembretes | não |
| `abrir-sessao` | Abre uma sessão **interativa** do Claude Code numa janela de terminal no repositório escolhido, com o pedido falado como primeira mensagem (você continua no PC) | sim |
| `rodar-script` | Roda um script da lista `scripts` da config (nome → comando fixo) | sim |

- Regras: a tabela de ações continua fechada; texto livre só em ações de leitura; `abrir-sessao` não usa `bypassPermissions` e herda as regras normais do Claude Code.
- Memória: a ponte guarda fatos que você mandar lembrar e os inclui no prompt da `conversa` (arquivo local, apagável por `esquecer`).
- **Arquivos**: `ponte/src/tarefas.ts`, `ponte/src/politica.ts`, `ponte/src/config.ts`, `ponte/src/acoes/**` (novo), `ponte/config/ponte.example.json`, `ponte/test/acoes*.test.ts`.
- **Testes**: cada ação com o `claude` falso; validação recusa `rodar-script` com comando que não esteja na lista; lembrete dispara no horário com relógio falso.
- **Pronto quando**: as 5 ações passam nos testes e aparecem no `ponte acoes` do robô.

### Frente F — Mensagens pelo celular via Cloudflare Tunnel (glados-assistant)

O que é gratuito, pela documentação da Cloudflare (lida em 24/12/2026):

- Plano Zero Trust **Free: US$ 0, até 50 usuários**, com Access (ZTNA) incluído.
- Túnel **nomeado** com endereço público exige **um domínio no Cloudflare**. Se `grtechsolucoes.com.br`
  (ou outro domínio seu) já estiver com DNS na Cloudflare, um subdomínio como `glados.<dominio>` sai de graça.
  **Sem domínio próprio, registrar um custa dinheiro**: aí a frente para e registra a pendência.
- Quick Tunnel (`trycloudflare.com`) é grátis e sem conta, mas é para teste, sem Access e com
  endereço aleatório: **não usar**, porque deixaria a ponte exposta sem login.
- Alternativa gratuita sem domínio, se ele preferir: Tailscale (plano pessoal), que não expõe nada à internet.

Desenho:

- Servidor HTTP **separado** na ponte, ouvindo só em `127.0.0.1:8788`; o `cloudflared` aponta para ele. A porta 8787 do robô **nunca** passa pelo túnel.
- **Cloudflare Access** na frente do hostname, política "somente o e-mail do Guilherme", login com código por e-mail ou Google.
- A ponte também valida o JWT do Access (cabeçalho `Cf-Access-Jwt-Assertion`) contra as chaves públicas do time e o `aud` da aplicação; sem JWT válido, 401. Nenhuma rota sem autenticação, inclusive arquivos estáticos.
- App do celular: PWA estática servida pela própria ponte (sem build pago, sem loja): campo de mensagem, lista de tarefas, resposta, botão para pedir ação da lista.
- Ações destrutivas: por padrão continuam esperando o **botão do robô**. Opcional `confirmarPeloCelular: true`, que exige código **TOTP** (RFC 6238, app autenticador grátis) além do Access.
- Limites: 10 mensagens por minuto; texto até 400 caracteres; tudo na auditoria com origem `celular`.
- **Arquivos**: `ponte/src/remoto/**`, `ponte/web/**`, `ponte/src/config-remoto.ts`, `ponte/config/remoto.example.json`, `docs/CELULAR.md`, `ponte/test/remoto*.test.ts`.
- **Testes**: sem JWT → 401; JWT com `aud` errado, expirado ou assinado por outra chave → 401; JWT válido (chave de teste) → aceita; servidor recusa ouvir fora de `127.0.0.1`; TOTP errado não confirma; ação destrutiva sem TOTP fica esperando o robô.
- **Pronto quando**: testes verdes e `docs/CELULAR.md` com o passo a passo do `cloudflared` e do Access, marcando o que é clique do Guilherme no painel da Cloudflare.

### Frente G — Qualidade (os dois repositórios, depois que A–F abrirem PR)

- CI do glados-bot: cache, `pio run`, `run_all.sh`, pytest, e checagem de tamanho do firmware (falhar se passar de 90% da flash).
- CI do glados-assistant: typecheck, testes, `npm audit --omit=dev` só como aviso.
- `docs/LICENCAS.md` nos dois repositórios com cada dependência e modelo usado.
- **Arquivos**: `.github/**`, `tests/host/run_all.sh`, `docs/LICENCAS.md`.
- **Pronto quando**: CI verde nos PRs de todas as frentes.

---

## 4. Dono de cada arquivo

| Caminho | Dono |
| --- | --- |
| glados-bot `firmware/src/main.cpp`, `comandos.cpp`, `botao.cpp`, `ponte_ui.cpp`, `rotinas.cpp` | Onda 0, depois só onda 2 |
| `rede.*`, `notifier.*`, `weather.*`, `llm_client.*` | A |
| `audio.*`, `voz_cliente.*`, `voice.h`, `fala.cpp` | B |
| `eye.*`, `emotions.*`, `icons*`, `data/**`, `tools/**`, `simulator/**` | D |
| `ponte.*`, `ponte_proto.h`, `gesto.*`, `gesto_logic.h` | ninguém na onda 1 (mudança só na onda 2) |
| `config.h`, `secrets.example.h` | A e B, cada um só na **sua seção** marcada por comentário |
| `tests/host/*` | cada frente cria os seus arquivos; `run_all.sh` é do G |
| glados-assistant `ponte/src/voz/**`, `config-voz.ts` | C |
| `ponte/src/tarefas.ts`, `politica.ts`, `config.ts`, `acoes/**` | E |
| `ponte/src/remoto/**`, `ponte/web/**`, `config-remoto.ts` | F |
| `ponte/src/protocolo.ts`, `servidor.ts`, `executor.ts` | ninguém na onda 1 (onda 2) |
| `ponte/persona/**` | D |
| `.github/**`, `docs/LICENCAS.md` | G |

---

## 5. Contratos fixos

### 5.1 Áudio robô ↔ ponte (WebSocket já existente)

- Mensagens JSON assinadas como hoje: `voz.inicio` `{ sessao, taxa: 16000, origem: "botao"|"wake" }`,
  `voz.fim` `{ sessao, quadros }`, `voz.texto` `{ sessao, texto }` (ponte → robô),
  `fala.inicio` `{ sessao, taxa: 16000 }`, `fala.fim` `{ sessao }` (ponte → robô).
- Quadros binários: `[1 byte tipo: 1=mic, 2=fala][4 bytes seq big-endian][PCM 16 bits mono, até 1280 bytes][32 bytes HMAC-SHA256]`.
  HMAC sobre `tipo ‖ seq ‖ pcm ‖ sessao` (sessao em ASCII), com a chave do pareamento.
  Seq começa em 0 a cada sessão; fora de ordem ou repetido = descarta a sessão.

### 5.2 Celular → ponte (HTTP atrás do Access)

- `POST /api/mensagem` `{ texto, acao?, repo? }` → `{ id }`; `GET /api/tarefas/:id` → estado e fala;
  `POST /api/tarefas/:id/confirmar` `{ totp }` (só com `confirmarPeloCelular`).
- Toda rota exige JWT do Access válido.

### 5.3 Ação nova na ponte

- Toda ação nova entra pela config e passa pela mesma validação de `config.ts`; nenhuma frente cria caminho que chame `claude` por fora do `GerenciadorTarefas`.

---

## 6. Onda 2 (integração, 1 agente)

1. Branch `frente/z-integracao` a partir de `feat/ponte-claude`, juntando os PRs das frentes na ordem A, D, B, C, E, F, G.
2. Ligar B + C de ponta a ponta (fala → texto → ação → resposta falada) e D (boca e pupila pelo nível do áudio).
3. Ligar o celular (F) às ações novas (E) e à fala do robô (o robô fala a resposta de mensagens do celular, se `falarMensagensDoCelular` estiver ligado).
4. Atualizar `docs/PONTE.md`, `docs/VOZ.md`, `docs/CELULAR.md` e os READMEs.
5. Reavaliar as 8 áreas com evidências de arquivo, como no doc de avaliação, e anotar no PR.

**Pronto quando**: CI verde nos dois repositórios e o roteiro manual da seção 7 passa.

---

## 7. Passos que só o Guilherme faz

| Passo | Por quê |
| --- | --- |
| Na placa: conferir o endereço da tela (`0x3C`/`0x3D`) e o sentido dos servos | O diagrama da LAFVIN não publica esses dois |
| Ligar a bateria 18650 antes de testar os servos | Só no USB a placa reinicia |
| Gravar o firmware e testar na placa (`pio run -t upload`) | Precisa da placa no USB |
| `claude auth login` na pasta da ponte e `npm run parear` | Login da sua conta e chave do robô |
| Domínio na Cloudflare, Access e `cloudflared tunnel login` | Conta e painel são seus |
| Configurar o app autenticador (TOTP), se ligar a confirmação pelo celular | O segredo do TOTP é seu |
| Revisar e fazer merge dos PRs | Merge na `main` é sempre seu |

### Roteiro manual final

1. Ligar o robô e a ponte; ver `PONTE OK`.
2. Dizer "GLaDOS, roda os testes do painel" (ou duplo toque no BOOT e falar); ouvir a resposta falada.
3. Pedir `corrigir-testes`; ver `SEGURE BOOT`; recusar; confirmar que nada mudou (`git status`).
4. Pelo celular, mandar "o que tenho pendente hoje?"; receber a resposta no celular e, se ligado, no robô.
5. Abrir o hostname do túnel numa janela anônima: tem que cair no login do Access.
