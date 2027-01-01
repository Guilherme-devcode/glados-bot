# Emoções

A GLaDOS tem humor — e ele muda o olho, o olhar e as respostas.

## Emoções

NEUTRA, FELIZ, BRAVA, ENTEDIADA, CURIOSA, SONOLENTA, SURPRESA,
CARINHOSA, TRISTE, DESCONFIADA, APAIXONADA, TONTA, ASSUSTADA,
CONVENCIDA, FESTEIRA, RINDO, MARAVILHADA, DESCOLADA, CHOROSA, ENVERGONHADA. Cada uma tem valência (bom/ruim, -1 a 1) e excitação
(calmo/agitado, 0 a 1), em `firmware/src/emotions.*`.

## Gatilhos

| Acontece | Emoção |
|---|---|
| Elogio ("você é ótima", "te amo") | CARINHOSA |
| Elogio com afinidade acima de 50 | APAIXONADA |
| Insulto ("você é chata", "cale a boca") | BRAVA |
| Sucesso (tarefa cumprida) | FELIZ |
| Falha | BRAVA |
| Novidade | SURPRESA |
| Interação depois de tédio/sono | CURIOSA |
| Ela ganha um jogo | CONVENCIDA |
| Despedida ("tchau", "vou dormir") | TRISTE |
| Pedido de senha | DESCONFIADA |
| Mão girando na frente do sensor | TONTA |
| Tapinha enquanto ela dorme | ASSUSTADA |
| 5 min sem interação (conta da última conversa) | ENTEDIADA |
| 20 min sem interação | soneca (SONOLENTA, dormindo) |
| Acordar / ligar | NEUTRA |

`expressao <humor>` no Serial mostra qualquer um; `demo rostos` passa por todos,
um a cada 2,5 s. `EmotionEngine::porNome()` converte o nome em emoção para o
Serial, o NLU e a ponte (aceita `sono`).

## Decaimento

O humor não fica preso: depois de 2 minutos no mesmo humor forte,
ele esfria para NEUTRA (ASSUSTADA, TONTA e RINDO, em 8 segundos). Depois de 5 minutos sem ninguém falar com
ela, vira ENTEDIADA. O tédio também passa em 2 minutos e volta se ninguém
falar por mais 5. Esfriar não conta como conversa. É o `EmotionEngine::tick()`, chamado no loop.

## Soneca

Depois de 20 minutos sem ninguém falar, tocar ou gesticular, ela dorme: olho
fechado, "Z" subindo, cabeça caída e tela a no máximo 10% de brilho. Dormindo não
há tédio, esfriamento, piscada nem ícone solto. O relógio é separado do tédio.

- **Acorda com:** linha no Serial, gesto, UP/DOWN, BOOT, voz, aviso da rede ou
  fim de timer. Em geral fica CURIOSA; com um tapinha, ASSUSTADA (sem bronca).
- **Não dorme** com pomodoro, reunião, voz, ou tarefa da ponte em andamento ou
  esperando o botão.
- `soneca` no Serial faz ela dormir na hora, para testar.

## Como aparece

Cada humor tem um rosto próprio, definido por parâmetros contínuos
(pálpebras de cima e de baixo, raiva, tristeza, sobrancelha, pupila,
tamanho do olho, desvio de olhar, boca do modo pet), em `firmware/src/eye.cpp`.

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
| TRISTE | a pálpebra cai nas duas pontas, brilho duplo, lágrima escorrendo |
| DESCONFIADA | olho espremido que espia de um lado para o outro |
| APAIXONADA | pupila em coração |
| TONTA | pupila em espiral girando |
| ASSUSTADA | olho menor, pupila mínima, treme 1 px, gota de suor |
| CONVENCIDA | olho semicerrado e inclinado, olha por cima |
| FESTEIRA | chapéu de festa e confete: é a cara dos parabéns |
| RINDO | olho apertado por baixo, sacudindo |
| MARAVILHADA | estrela na pupila |
| DESCOLADA | óculos escuros |
| CHOROSA | pálpebra triste e lágrimas dos dois lados |
| ENVERGONHADA | bochechas riscadas, olhar fugindo |

Por cima de qualquer humor cabe um **enfeite** (`GladosEye::enfeitar`): `festa`, `natal`, `bruxa`,
`coelho`, `palha`, `coracoes` e `fogos`. Quem manda é o app, pela data (`{"op":"enfeite","v":"natal","ms":10000}`),
e renova enquanto ela dura. O chapéu fica parado; confete, neve, corações e fogos vêm em rajadas
de 9 s a cada 45 s, porque cada quadro ocupa o I2C. Na prévia só existe o chapéu de festa.
| (soneca) | olho fechado e "Z" subindo |

No modo pet, os olhos são dois retângulos cheios de cantos redondos, sem pupila,
com uma boca grossa entre eles: quem olha é o rosto inteiro. As mesmas pálpebras valem para cada olhinho (espelhadas: a raiva
desce por dentro, a tristeza cai por fora), coração e espiral aparecem dentro do olho e a boca vai do
sorriso à curva para baixo.

A pupila troca de forma com o olho fechado. As animações contínuas andam a 10 passos
por segundo (a soneca, a 4), porque cada quadro ocupa o I2C por mais de 20 ms; os
outros rostos, parados, não redesenham nada.

## O que ela está fazendo

Por cima do humor há uma camada de atividade (`EyeActivity`). Ela soma um
gesto ao rosto, sem trocar o humor: dá para pensar brava e ouvir feliz.

| Estado | Olho | Modo pet |
|---|---|---|
| OUVINDO | anel fino fecha em volta da íris; a pupila abre com o nível do microfone; o olhar quase para | os olhos crescem com o som, a boca encolhe |
| PENSANDO | o anel vira um arco grosso que gira (0,8 volta/s); pupila um pouco menor | o rosto dá voltas |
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

## Modo Wheatley

`modo wheatley` troca o olho por um globo com íris de lâminas entre duas placas de
metal. As placas são as pálpebras: nunca somem, entortam (parâmetro `RO`) e batem
com a fala. Os 14 humores e a soneca valem aqui também.

- **Jeito:** olha em volta a cada 0,45 a 1,9 s, pisca mais e em dobro. O pescoço só
  acompanha um olhar em cada três (`getCabeca()`), para poupar os servos.
- **Falas:** frases próprias, originais (`wheatley_*` em `data/personality.json`).
- **Voltar:** `modo glados`, segurar BOOT 2 s ou acenar (GLaDOS, pet, Wheatley).
  Ao reiniciar, o robô volta como GLaDOS.

## Anel de foco

`eye.setProgresso(fracao)` (1 a 0; negativo desliga) desenha um arco fino entre o anel
e a íris que encurta com o tempo; no modo pet, uma linha na base da tela. Some
enquanto ela ouve ou pensa. Hoje só o pomodoro usa.

## Transições

Nada corta de um rosto para outro. Cada parâmetro anda até o alvo por
uma mola amortecida (`kK` e `kZ` em `eye.cpp`), então o rosto se
desmancha de um humor no outro e passa um pouco do ponto antes de
assentar. Uma piscada curta e rasa acompanha toda troca de humor e
esconde o meio do caminho. A troca de modo fecha o olho por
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
`tests/host/t_rostos.sh` cobre os rostos novos, o pet, a soneca e o anel de foco
(`rostos mostra TRISTE` desenha o rosto no terminal).

- **Olhar:** BRAVA olha de cima, ENTEDIADA olha para o lado,
  CURIOSA olha para o outro lado, SONOLENTA olha para baixo.
- **Gimbal:** segue o olhar, então a cabeça acompanha a emoção.
- **Fala:** `gladosLinhaPorEmocao()` em `personality.h` escolhe a
  frase pelo humor atual.

## No simulador

O mesmo modelo, simplificado: `GladosSim.emocao`, `emocao_tick()`
(5 min sem falar = tédio) e o olho ASCII muda por emoção.
Digite `emocao` para ver humor, afinidade e interações.

## Humor de fundo, pensamento, bocejo e sonho

- **Fundo** (`EmotionEngine::setFundo`): quando a emoção esfria, volta para o humor que o app mandou (op `humor`), e não sempre para a neutra.
- **Pensar** (`refletir`): assim que a pessoa para de falar, o olhar foge para um canto de cima e as pálpebras apertam até a resposta chegar.
- **Atender** (`atender`): a voz começa e o olho vai para o centro.
- **Bocejo** (`bocejar`): fecha devagar, segura e abre, com o gesto do pescoço.
- **Sonho** (`sonhar`): só dormindo. Um balão com ícone e uma palavra no lugar dos "Z".
