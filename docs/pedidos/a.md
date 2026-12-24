# Pedidos da frente A à integração

## 1. `comandos.cpp`: remover o LLM legado

Apagar o bloco do topo (`llm_client.h` não existe mais):

```cpp
#if __has_include("llm_client.h")  // legado: some quando a frente A remover o arquivo
#include "llm_client.h"
#define GLADOS_TEM_LLM
static LlmClient llm;
#endif
```

e, em `responder()`, tudo de `#ifdef GLADOS_TEM_LLM` até o `#endif` correspondente.

## 2. Clima que chega depois

`weatherFetch()` não bloqueia: sem valor em cache, devolve `ok = false` e agenda
a busca. O cache se renova sozinho a cada 15 min, então isso só acontece logo
depois de ligar. Hoje, nesse caso, ela responde que não tem internet. Em `comandos.cpp`:

```cpp
static void dizerClima(const Clima& c) {
  mostrarIcone(feat::iconeClima(c.codigo), String((int)(c.temp + (c.temp >= 0 ? 0.5f : -0.5f))) + " GRAUS");
  falar(gladosFmt(GLADOS_DIZ(G_CLIMA_FMT), String(c.temp, 0) + " graus"));
}

static bool falarClima() {
  Clima c = weatherFetch();
  if (c.ok) { dizerClima(c); return true; }
  if (!weatherBuscando()) return false;  // sem Wi-Fi: assistente offline
  mostrarIcone("wifi", "CLIMA");
  return true;                           // a resposta sai em comandosTick()
}
```

e no começo de `comandosTick()`:

```cpp
  Clima clima;
  if (weatherTake(clima)) {
    if (clima.ok) dizerClima(clima);
    else falar(GLADOS_DIZ(G_CLIMA_ERRO));
  }
```

## 3. `fala.cpp`: alimentar o watchdog (importante)

O loop reinicia a placa se passar de 10 s sem voltar. A frente A já alimenta entre
os módulos, mas uma rajada de eventos da ponte (até 8, com 1,2 s de fala cada,
depois de 3 s de mDNS e 5 s de TCP) pode estourar. Uma linha resolve todas as falas:

```cpp
#include "rede.h"
// dentro do while de animarPor():
    redeAlimentar();
```

Vale o mesmo para qualquer espera longa nova no loop (áudio, voz).

## 4. `ponte.cpp`

- Em `descobrir()`, depois de `MDNS.queryService(...)`: `redeAlimentar();` (com `#include "rede.h"`).
- Trocar `WiFi.status() != WL_CONNECTED` por `!redeConectada()` em `tick()`: no core
  2.0.17 o `status()` continua "conectado" quando a queda é por AUTH_EXPIRE.

## 5. Docs que ainda citam o LLM da OpenAI

`README.md` (tabela, seção 2, árvore de arquivos), `docs/ARCHITECTURE.md` (linhas de
`llm_client`, a decisão "Falha do LLM é silenciosa"; e `rede.h/.cpp` agora também cuida
do watchdog, com `rede_estado.h`, `http_tarefa.*`, `http_resposta.h`, `tls_raizes.h` e
`notify_proto.h` novos), `docs/LEARNING.md`, `docs/NLU.md`, `docs/PERSONALITY.md`.
O simulador (`simulator/`, frente D) ainda aceita `OPENAI_API_KEY`.

## 6. CI (frente G)

`tests/host/t_tls.sh` precisa de `libmbedtls-dev` (Apache-2.0; só no PC, para o teste)
e do `openssl`. Sem o pacote ele falha de propósito, em vez de se pular.
