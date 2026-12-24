# Ponte com o Claude Code no PC

A GLaDOS pede tarefas a um serviço no seu PC, a **ponte**
([glados-assistant](https://github.com/Guilherme-devcode/glados-assistant), pasta `ponte/`),
que roda o Claude Code com o login da sua assinatura. Sem API key de IA.

```
Robô ──WebSocket :8787/ws + HMAC──► ponte (Node) ──claude -p──► Claude Code
  ▲                                     │
  └── aceita · progresso · "segure o botão" · fim (fala, emoção, ícone)
```

## Como usar

1. No PC, siga o README do glados-assistant: `npm install`, `npm run parear`, `npm start`.
2. No monitor Serial do robô (115200), cole UMA vez o que o `parear` mostrou:
   ```
   ponte chave <64 dígitos hex>
   ```
3. O robô acha o PC por mDNS. Se não achar (rede que bloqueia mDNS), grave o IP:
   ```
   ponte host 192.168.0.10
   ```
4. Quando conectar, aparece o ícone de Wi-Fi com `PONTE OK`. Veja as ações:
   ```
   ponte acoes
   ```

## Comandos

| Comando | O que faz |
| --- | --- |
| `ponte` | Estado: chave, host, conexão, se há plano esperando o botão |
| `ponte acoes` | Lista as ações que a ponte liberou, com repositórios |
| `ponte <acao> [repo] [texto]` | Pede uma tarefa. Ex.: `ponte testes painel-jobs`, `ponte pergunta glados-bot o que faz o eye.cpp?` |
| `ponte nao` | Recusa o plano que está esperando o botão |
| `ponte cancelar` | Pede para a ponte cancelar a última tarefa |
| `ponte chave <hex>` | Grava a chave na NVS |
| `ponte host <ip> [porta]` / `ponte host auto` | IP fixo ou volta a procurar por mDNS |
| qualquer frase que o robô não entende sozinho | Vai para a ação `conversa`, se a ponte estiver conectada |

## Confirmação no botão

Ações que alteram arquivos (por exemplo `corrigir-testes`) rodam em duas etapas:

1. A ponte roda o Claude **só com leitura** e manda o plano.
2. O robô mostra o ícone de alerta com `SEGURE BOOT`, fala o plano e espera.
3. **Segure o BOOT por 2 s** para aprovar. `ponte nao` ou esperar o tempo acabar recusa.
4. Aprovado, a ponte retoma a mesma sessão com as ferramentas de edição.

Enquanto há plano esperando, segurar o BOOT aprova em vez de trocar de modo, e o toque curto
não vira tapinha. **Não existe `ponte sim`**: um programa no PC consegue escrever na porta
serial, então aprovação só pelo botão físico.

## Segurança do lado do robô

- Chave de 32 bytes na NVS (namespace `ponte`), nunca no código nem no git.
- Toda mensagem é assinada com HMAC-SHA256 (mbedtls do ESP32); mensagens da ponte com
  assinatura errada, nonce repetido ou relógio fora de 30 s são descartadas.
- O robô só manda nome de ação, nome de repositório e, nas ações de leitura, o texto falado.

## Arquivos

| Arquivo | Papel |
| --- | --- |
| `firmware/src/ponte_proto.h` | Partes puras: texto assinado, hex, nonce, comandos do Serial |
| `firmware/src/ponte.h/.cpp` | Cliente WebSocket, mDNS, NVS, fila de eventos |
| `firmware/src/ponte_ui.cpp`, `botao.cpp`, `comandos.cpp` | `tratarPonte()`: ícones, fala e emoção; botão; conversa livre |
| `tests/host/ponte_test.cpp` | Testa o protocolo no PC com o mesmo vetor de HMAC da ponte |

## Limites desta versão

- Não testado na placa ainda. As partes puras têm teste no PC; a compilação para o ESP32 roda
  no GitHub Actions (`.github/workflows/firmware.yml`).
- WebSocket sem TLS na rede local (o HMAC garante autenticidade, não sigilo).
- A busca por mDNS bloqueia o loop por até ~3 s, a cada 30 s, só enquanto a ponte não foi achada.
- O `.ino` de arquivo único do Arduino IDE não tem a ponte.
