# Aprendizado

A GLaDOS aprende com você — e lembra depois de desligar.

## O que ela aprende

- **Nome:** `meu nome e Guilherme` (já vem como padrão).
- **Fatos:** `lembre que minha comida favorita é pizza` ou
  `aprenda que eu gosto de café`. Chave + valor, até 20 fatos.
- **Preferências:** até 5 pares chave/valor internos
  (`setPreference` / `getPreference` em `memory.*`).
- **Afinidade:** -100 a 100. Sobe 2 por interação positiva
  (elogio, conversa, aprendizado) e cai 1 por interação negativa.
  Com afinidade acima de 20, "você gosta de mim?" tem outra resposta.
- **Interações:** contador total de conversas.
- **Últimos tópicos:** os 5 últimos assuntos, que vão como contexto
  para o LLM (sem expor a flash inteira).

## Como funciona no firmware

`firmware/src/memory.*`, com `Preferences` (NVS, namespace
`glados`): nome, afinidade, interações, fatos (`fk0`/`fv0`...),
preferências. `load()` no boot, `save()` a cada mudança.
Nada sai do aparelho — não há envio de memória para nenhum servidor,
exceto o resumo curto (`contextSummary()`) que vai junto com a
pergunta ao LLM, só quando o LLM está configurado.

## Como perguntar o que ela sabe

```
o que voce sabe sobre mim
```

Ela recita os fatos, a contagem de interações e a afinidade —
com sarcasmo, é claro.

## Esquecer

No firmware: `forgetFact("comida favorita")` (não há comando Serial
para isso ainda — é um TODO pequeno e explícito). No simulador,
apague `simulator/glados_memory.json` para resetar tudo.

## No simulador

Mesma ideia, em JSON (`simulator/glados_memory.json`): nome, fatos,
afinidade, interações, lembretes e tópicos. Os testes em
`tests/test_offline.py` cobrem aprender, lembrar, persistir entre
duas instâncias e afinidade subindo/descendo.
