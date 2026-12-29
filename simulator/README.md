# Simulador — GLaDOS Assistant (sem hardware)

A mesma assistente do firmware ESP32-S3, rodada no terminal do seu
computador. Útil para testar a personalidade, as intenções offline,
as emoções e o aprendizado antes de gravar no robô.

## Rodar

```bash
cd simulator
python3 glados_sim.py
```

Requer só Python 3.8+ (só biblioteca padrão, sem instalar nada).

Tudo roda local: sem rede e sem chave de API. No robô, a frase que ele não
entende sozinho vai para a ponte com o Claude Code no PC
([docs/PONTE.md](../docs/PONTE.md)); o simulador não tem ponte e responde
com as frases dela.

## Rosto

`faces_preview.html` (abra no navegador) roda o mesmo motor do `eye.cpp`:
humores, estados (ouvindo, pensando, falando) com nível de som simulado ou no
controle, transições quadro a quadro, piscada, ícones, modo pet com qualquer humor,
soneca e anel de foco.

## Comandos

```
ajuda                    lista os comandos
falar                    GLaDOS diz uma frase
modo glados | modo pet   troca o modo (muda o olho ASCII)
olhar esquerda|direita|cima|baixo|centro
expressao triste         muda o humor (os 14 do robô)
emocao                   emoção atual, afinidade e interações
aprenda comida favorita = pizza
lembre que minha comida favorita é pizza
o que voce sabe sobre mim
meu nome e Guilherme
que horas sao | que dia e hoje
timer 5 minutos          (avisa quando acaba, na próxima linha que você digitar)
lembrete comprar café | lembretes
me conta uma piada | quanto e 12 * 8 | clima
sair
```

## Dados

O aprendizado é salvo em `glados_memory.json`, ao lado deste arquivo:
nome, fatos, afinidade, interações, lembretes e últimos tópicos.
Apague o arquivo para "resetar" a memória dela — ela vai fingir
que não liga.

## Testes

```bash
cd ..   # raiz do repo
python3 -m pytest tests/ -v
# sem pytest instalado:
python3 tests/test_offline.py
```
