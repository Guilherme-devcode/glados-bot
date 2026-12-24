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
| 5 min sem interação (conta da última conversa) | ENTEDIADA |
| Acordar / ligar | NEUTRA |

## Decaimento

O humor não fica preso: depois de 2 minutos no mesmo humor forte,
ele esfria para NEUTRA. Depois de 5 minutos sem ninguém falar com
ela, vira ENTEDIADA. O tédio também passa em 2 minutos e volta se ninguém
falar por mais 5. Esfriar não conta como conversa. É o `EmotionEngine::tick()`, chamado no loop.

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

## O que ela está fazendo

Por cima do humor há uma camada de atividade (`EyeActivity`). Ela soma um
gesto ao rosto, sem trocar o humor: dá para pensar brava e ouvir feliz.

| Estado | Olho | Modo pet |
|---|---|---|
| OUVINDO | anel fino fecha em volta da íris; a pupila abre com o nível do microfone; o olhar quase para | pupilas crescem com o som, boca encolhe |
| PENSANDO | o anel vira um arco grosso que gira (0,8 volta/s); pupila um pouco menor | os olhinhos dão voltas |
| FALANDO | a pupila pulsa com o nível da fala | a boca abre com a fala |

```cpp
eye.setActivity(EyeActivity::OUVINDO);  // vale até a próxima chamada
eye.setAudioLevel(nivel);               // 0..1, a cada volta do loop
eye.setSpeaking(true);                  // cobre a atividade; false devolve a anterior
```

Sem áudio (ninguém alimenta o nível, ou não houve som nenhum nessa fala), FALANDO
usa um pulso sintético. Depois do primeiro som, nível 0 é pausa e a pupila
descansa. O nível é suavizado: sobe em ~35 ms e desce em ~140 ms. Ícones
continuam com prioridade sobre tudo isso.

## Transições

Nada corta de um rosto para outro. Cada parâmetro anda até o alvo por
uma mola amortecida (`kK` e `kZ` em `eye.cpp`), então o rosto se
desmancha de um humor no outro e passa um pouco do ponto antes de
assentar. Uma piscada curta e rasa acompanha toda troca de humor e
esconde o meio do caminho. A troca GLaDOS <-> pet fecha o olho por
completo, troca o modo com o olho fechado e abre de novo.

As atividades usam o mesmo motor: cada uma tem uma intensidade de 0 a 1 com
mola própria, e trocar de estado só muda os alvos. Por isso dá para
interromper em qualquer ponto sem salto: o anel de OUVINDO se abre e vira o
arco de PENSANDO. Uma piscada interrompida por outra continua de onde a
pálpebra estava.

Também há movimento de vida: piscada automática (às vezes dupla),
olhar que desliza em vez de pular, microssacadas, e a pupila pulsa
enquanto ela fala. Nada usa `delay()`: o loop chama `eye.tick()` o
tempo todo e o olho se limita a ~30 quadros por segundo
(`OLED_I2C_HZ` em `config.h`: 800 kHz; se a tela falhar, use 400000).

Para ver tudo sem a placa: `simulator/faces_preview.html`. Ele usa o
mesmo motor, mostra os quadros de qualquer transição (humor e atividade) e
simula o nível do som. Testes: `tests/host/t_atividade.sh`; com
`atividade quadros` ele imprime a sequência que a prévia deve repetir.

- **Olhar:** BRAVA olha de cima, ENTEDIADA olha para o lado,
  CURIOSA olha para o outro lado, SONOLENTA olha para baixo.
- **Gimbal:** segue o olhar, então a cabeça acompanha a emoção.
- **Fala:** `gladosLinhaPorEmocao()` em `personality.h` escolhe a
  frase pelo humor atual.

## No simulador

O mesmo modelo, simplificado: `GladosSim.emocao`, `emocao_tick()`
(5 min sem falar = tédio) e o olho ASCII muda por emoção.
Digite `emocao` para ver humor, afinidade e interações.
