# Funções do robô

Além do olho, dos ícones e da personalidade, o robô faz isto. Tudo funciona offline, exceto o que diz "Wi-Fi".

| Função | Como usar (Serial) | O que acontece |
|---|---|---|
| **Pomodoro** | `pomodoro 25 5` / `pomodoro` / `pomodoro parar` | Ícone de timer, sino e café; a cada 4 focos vem pausa longa (15 min). O tempo que falta aparece como um anel fino no olho |
| **Rostos** | `expressao triste` / `demo rostos` | 14 humores, no olho e no modo pet (lista em [EMOTIONS.md](EMOTIONS.md)) |
| **Soneca** | automático (20 min sem interação) / `soneca` | Fecha o olho, "Z" subindo, cabeça caída, tela a 10%. Qualquer interação acorda |
| **Brilho** | "brilho 50%" | Dormindo a tela fica em até 10%; de madrugada, em até 40%. Depois volta ao escolhido |
| **Modo reunião** | `reuniao 30` / `reuniao fim` | Fica quieta (sem fala espontânea nem ícones soltos), olha para baixo; no fim, sino |
| **Tapinha** | toque curto no botão BOOT (< 0,7 s) | Bronca; se a afinidade passar de 20, coração e aceita. Se ela dormia, acorda no susto. Segurar 2 s ainda troca de modo |
| **Gestos** | aceno / cima ou baixo / esquerda ou direita / mão girando | Troca de modo / faz que sim / fica curiosa / fica tonta. Nunca aprova tarefa |
| **Madrugada** | automático (0h–5h, com hora sincronizada) | Uma vez por noite: lua e "vá dormir" |
| **Seguir de perto** | algo a uns 15 cm do sensor de gestos | Olho e cabeça acompanham mão, rosto ou objeto (o sensor não sabe qual). O sensor gira com a cabeça, e a conta desconta isso. Ignora a mancha da mesa; cansa de objeto parado após 20 s. Liga e inverte no app, em Controles. Lógica em `seguir_logic.h` |
| **Servos expressivos** | automático, ou `gesto <nome>` | 16 gestos (`sim nao tremer cair curiosa pulo bocejo espreguicar procurar duvida desprezo suspiro danca susto pensar animada`), postura por humor, balanço ao falar e olhadas quando parada. Alcance de até 55° para os lados e 38° para cima e para baixo; três tamanhos no app (Suave, Normal, Amplo). Queda de tensão diminui um tamanho sozinha |
| **Susto** | barulho súbito e alto | Pula e arregala; no máximo uma vez por minuto |
| **Tela no app** | automático com o app aberto | O app mostra o que está aceso no OLED, ao vivo |
| **Jogos na tela** | UP e DOWN juntos, toque curto · `jogo` · `jogo velha` | Velha, pedra papel tesoura, memória, número secreto, forca e pong. Ver [abaixo](#jogos-na-tela) |
| **Jogos rápidos** | `jogo dado` · `jogo ppt pedra` · `jogo parimpar par 3` | Ícone com o resultado e zombaria |
| **Clima** (Wi-Fi) | `clima` | Sol, nublado, chuva ou raio + temperatura (Open-Meteo, sem chave) |
| **Painel de dev** (Wi-Fi) | `GITHUB_REPO` em `secrets.h` | PR novo → ícone `pr`; build verde → `ok`; build quebrada → `erro` (ela comenta) |
| **Alertas** (Wi-Fi) | `tools/notificar.py <ip> --icone chat --falar` | Qualquer ícone, com fala se `--falar` (`chat`, `moeda` e `email` viram "lead novo") |
| **Reunião por HTTP** (Wi-Fi) | `tools/notificar.py <ip> --icone agenda --reuniao 30` | Liga o modo reunião de fora |

Coordenadas do clima: `WEATHER_LAT` e `WEATHER_LON` em `secrets.h` (padrão: Sobral, CE).

## Alertas da GR Tech (leads)

O robô precisa ser alcançado pela sua rede. O mais simples é um script no seu PC ou servidor local que recebe o webhook do formulário e chama o robô:

```bash
python3 tools/notificar.py <ip-do-robo> --icone chat --texto "LEAD NOVO" --falar
```

O GitHub Actions roda na nuvem e **não alcança** o IP da sua casa; por isso o painel de dev usa a consulta do próprio robô à API do GitHub.

## Jogos na tela

Rodam inteiros no robô: sem PC, sem Wi-Fi e sem Claude. As regras estão em `jogos_logic.h`, o desenho em `jogos_tela.h`.

| Botão | Faz |
|---|---|
| UP e DOWN juntos, toque curto | Abre a lista (3 s ainda abrem a rede de configuração) |
| UP, DOWN | Escolhem; no pong, a raquete; no número, segurar acelera |
| BOOT | Joga ou confirma; no fim da partida, começa outra |
| BOOT por 1 s | Volta para a lista, e da lista para o rosto |

Na memória, UP, BOOT e DOWN são os três símbolos, na ordem da tela. O recorde fica gravado. Dois minutos sem jogar e o rosto volta.
Durante a partida ela não dorme, não puxa assunto e não mexe a cabeça. Um plano da ponte e o despertador passam na frente.

Por comando: `jogo velha`, `jogo ppt`, `jogo memoria`, `jogo numero`, `jogo forca`, `jogo pong`, `jogo sair` e a jogada, `jogo diz 5`.

## Voz

Duplo toque no BOOT e fale. Precisa da ponte no PC: veja [VOZ.md](VOZ.md).

## Música

O ícone `musica` já existe (`icone musica NOME DA FAIXA` ou `tools/notificar.py <ip> --icone musica --texto ...`). Ele pulsa por animação, não pelo som.

## O que foi testado

No PC: a lógica de pomodoro, reunião, jogos, toque e clima (`tests/host/features_test.cpp`) e o movimento dos gestos do gimbal. O firmware inteiro compila no CI. **Nada foi testado na placa.** Teste no hardware, começando por `pomodoro 1 1` e `jogo dado`.
