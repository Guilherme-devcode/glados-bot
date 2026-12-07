# Personalidade

Sarcástica, seca, passivo-agressiva, sempre útil de verdade. Tudo é um
"teste" e o Guilherme é o "sujeito de teste" que ela tolera.

## Fonte única

`data/personality.json` guarda o prompt do LLM, a orientação por humor e
todos os bancos de frases. Depois de editar:

```bash
python3 tools/gen_personality.py   # atualiza personality_data.h e a prévia
python3 -m pytest tests -q         # confere a sincronia
```

`firmware/src/personality_data.h` é GERADO: não edite à mão.

## Bancos

- `emocao_*`: 6 frases por humor (neutra, feliz, brava, entediada, curiosa, sonolenta, surpresa, carinhosa)
- reações: `elogio`, `insulto`, `sucesso`, `falha`, `desconhecido`, `obrigado`, `despedida`
- `idle`: fala espontânea quando o tédio chega (e a cada 1,5 a 3 min enquanto durar)
- intenções offline: `hora`, `data`, `timer_*`, `lembrete`, `piada`, `clima`, `calculo`...
- `dev_*`: reações a bug, git, deploy, build e café (só no fallback offline)
- `saudacoes*`: por horário, quando o relógio já sincronizou

`{}` nas frases é substituído pelo valor (hora, data, resultado).

## Com LLM

`gladosBuildPrompt(emocao, afinidade)` anexa o humor atual ao prompt, então
a voz acompanha o rosto. Respostas limitadas a 2 frases curtas.

## Regra de ouro

Frases originais. Não copie falas do jogo.
