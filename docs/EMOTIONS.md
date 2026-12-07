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

Cada humor tem um rosto próprio, definido por parâmetros contínuos
(pálpebras de cima e de baixo, raiva, sobrancelha, pupila, tamanho do
olho, desvio de olhar), em `firmware/src/eye.cpp`.

| Humor | Rosto |
|---|---|
| NEUTRA | olho aberto, pupila média |
| FELIZ | pálpebra de baixo sobe em arco, olho "sorrindo", pupila grande |
| CARINHOSA | sorriso mais suave, pupila grande, brilho duplo |
| BRAVA | corte inclinado em cima, pupila pequena, olha um pouco de cima |
| ENTEDIADA | meia-pálpebra reta, olha de lado e para baixo |
| SONOLENTA | pálpebra caída, olha para baixo |
| CURIOSA | sobrancelha solta acima do anel, pupila grande, olha de lado |
| SURPRESA | olho maior, pupila minúscula (com um "quique" da mola) |

## Transições

Nada corta de um rosto para outro. Cada parâmetro anda até o alvo por
uma mola amortecida (`kK` e `kZ` em `eye.cpp`), então o rosto se
desmancha de um humor no outro e passa um pouco do ponto antes de
assentar. Uma piscada curta e rasa acompanha toda troca de humor e
esconde o meio do caminho. A troca GLaDOS <-> pet fecha o olho por
completo, troca o modo com o olho fechado e abre de novo.

Também há movimento de vida: piscada automática (às vezes dupla),
olhar que desliza em vez de pular, microssacadas, e a pupila pulsa
enquanto ela fala. Nada usa `delay()`: o loop chama `eye.tick()` o
tempo todo e o olho se limita a ~30 quadros por segundo
(`OLED_I2C_HZ` em `config.h`: 800 kHz; se a tela falhar, use 400000).

Para ver tudo sem a placa: `simulator/faces_preview.html`. Ele usa o
mesmo motor e mostra os quadros de qualquer transição.

- **Olhar:** BRAVA olha de cima, ENTEDIADA olha para o lado,
  CURIOSA olha para o outro lado, SONOLENTA olha para baixo.
- **Gimbal:** segue o olhar, então a cabeça acompanha a emoção.
- **Fala:** `gladosLinhaPorEmocao()` em `personality.h` escolhe a
  frase pelo humor atual.

## No simulador

O mesmo modelo, simplificado: `GladosSim.emocao`, `emocao_tick()`
(5 min sem falar = tédio) e o olho ASCII muda por emoção.
Digite `emocao` para ver humor, afinidade e interações.
