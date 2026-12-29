# Entendimento de frases (sem internet)

`firmware/src/nlu.cpp` transforma uma frase livre em português em uma intenção
com parâmetros, 100% local. Ele roda antes da ponte; a ação `conversa` do
Claude no PC só é chamada quando nada é entendido.

## Como funciona
1. Normaliza: minúsculas, sem acento, gírias (`vc`, `pra`, `vlw`), `10min` → `10 min`.
2. Números por extenso viram dígitos: "vinte e cinco", "meia hora", "meio-dia".
3. Procura palavras-chave com sinônimos e tolera 1 erro de digitação em palavras longas.
4. Extrai parâmetros: durações, horários, contas, unidades, opções, datas.

## O que ela entende (exemplos)
| Tipo | Exemplos |
|---|---|
| Timer | "timer de 10 minutos", "me avisa daqui a uma hora e meia", "timer da pizza 15 min", "cancela o timer", "quanto falta" |
| Alarme | "acorda às 7 e meia da manhã" (precisa de Wi-Fi/NTP para a hora) |
| Lembrete | "me lembra de beber água em meia hora", "lembrete amanhã às 9 pagar boleto", "meus lembretes" |
| Contas | "quanto é 15% de 200", "raiz de 144", "metade de 80", "2 elevado a 10" |
| Conversão | "10 km em milhas", "30 celsius para fahrenheit", "5 libras em kg" |
| Hora/data | "que horas são", "que dia é amanhã", "quantos dias faltam pro natal" |
| Foco | "pomodoro", "pomodoro 50 10", "reunião de 1 hora", "fim da reunião" |
| Jogos | "joga um dado", "d20", "cara ou coroa", "pedra papel tesoura, vou de pedra", "sorteia de 1 a 100", "escolhe entre pizza e sushi" |
| Senha | "gera uma senha de 20 caracteres" (só sai na Serial) |
| Memória | "meu nome é Ana", "lembre que minha cor favorita é azul", "qual é minha cor favorita", "esquece isso" |
| Robô | "olha pra esquerda", "fica brava" (os 14 humores: "fica triste", "faz cara de convencida"...), "pisca", "brilho 50%", "modo pet", "modo wheatley" |
| Conversa | "oi", "bom dia", "obrigado", "você é incrível", "conta uma curiosidade", "o que você faz" |

Vários timers e lembretes agendados rodam ao mesmo tempo (até 6).

## Testes
`tests/host/nlu_test.cpp` tem ~270 frases e 15 frases que NÃO devem casar:

```
g++ -std=c++17 -O1 -Ifirmware/src tests/host/nlu_test.cpp firmware/src/nlu.cpp -o /tmp/nlu_t && /tmp/nlu_t
```

## Limites
- Não conversa livremente nem entende contexto de várias frases: isso é a ponte (`docs/PONTE.md`).
- Sem relógio sincronizado (sem Wi-Fi), horários absolutos não funcionam; durações sim.
- O simulador Python ainda usa as intenções antigas.
- Integração com o hardware (main.cpp) só foi checada por compilação, não no ESP32.
