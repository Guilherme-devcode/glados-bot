# Emoções

A GLaDOS tem humor — e ele muda o olho, o olhar e as respostas.

## Emoções

NEUTRA, FELIZ, BRAVA, ENTEDIADA, CURIOSA, SONOLENTA, SURPRESA,
CARINHOSA. Cada uma tem valência (bom/ruim, -1 a 1) e excitação
(calmo/agitado, 0 a 1), em `firmware/src/emotions.*`.

## Gatilhos

| Acontece | Emoção |
|---|---|
| Elogio ("você é ótima", "te amo") | CARINHOSA |
| Insulto ("você é chata", "cale a boca") | BRAVA |
| Sucesso (tarefa cumprida) | FELIZ |
| Falha | BRAVA |
| Novidade | SURPRESA |
| Interação depois de tédio/sono | CURIOSA |
| 5 min sem interação | ENTEDIADA |
| Acordar / ligar | NEUTRA |

## Decaimento

O humor não fica preso: depois de 2 minutos no mesmo humor forte,
ele esfria para NEUTRA. Depois de 5 minutos sem ninguém falar com
ela, vira ENTEDIADA. É o `EmotionEngine::tick()`, chamado no loop.

## Como aparece

- **Olho:** BRAVA fecha a "sobrancelha" (linha inclinada),
  SONOLENTA fecha a pálpebra até 45%, FELIZ/CARINHOSA estreita o
  olho, SURPRESA abre tudo e dilata a pupila, CURIOSA levanta a
  sobrancelha de um lado e dilata a pupila.
- **Olhar:** BRAVA olha de cima, ENTEDIADA olha para o lado,
  CURIOSA olha para o outro lado, SONOLENTA olha para baixo.
- **Gimbal:** segue o olhar — a cabeça acompanha a emoção.
- **Fala:** `gladosLinhaPorEmocao()` em `personality.h` escolhe a
  frase pelo humor atual.

## No simulador

O mesmo modelo, simplificado: `GladosSim.emocao`, `emocao_tick()`
(5 min sem falar = tédio) e o olho ASCII muda por emoção.
Digite `emocao` para ver humor, afinidade e interações.
