# Funções do robô

Além do olho, dos ícones e da personalidade, o robô faz isto. Tudo funciona offline, exceto o que diz "Wi-Fi".

| Função | Como usar (Serial) | O que acontece |
|---|---|---|
| **Pomodoro** | `pomodoro 25 5` / `pomodoro` / `pomodoro parar` | Ícone de timer, sino e café; a cada 4 focos vem pausa longa (15 min) |
| **Modo reunião** | `reuniao 30` / `reuniao fim` | Fica quieta (sem fala espontânea nem ícones soltos), olha para baixo; no fim, sino |
| **Tapinha** | toque curto no botão BOOT (< 0,7 s) | Bronca; se a afinidade passar de 20, coração e aceita. Segurar 2 s ainda troca de modo |
| **Madrugada** | automático (0h–5h, com hora sincronizada) | Uma vez por noite: lua e "vá dormir" |
| **Servos expressivos** | automático, junto das emoções | Brava treme, feliz concorda, sonolenta cai, surpresa pula, curiosa inclina |
| **Jogos** | `jogo dado` · `jogo ppt pedra` · `jogo parimpar par 3` | Ícone com o resultado e zombaria |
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

## Ainda não feito: voz

Microfone e alto-falante não vêm no kit. Para "ei glados" falado e resposta em áudio, o caminho é um microfone I2S (INMP441) e um amplificador I2S (MAX98357A) com alto-falante, cerca de R$ 30 no total. Quando tiver, o ponto de encaixe é `voice.h`.

## Música

O ícone `musica` já existe (`icone musica NOME DA FAIXA` ou `tools/notificar.py <ip> --icone musica --texto ...`). Ele pulsa por animação, não pelo som: o robô não tem microfone para ouvir o ritmo.

## O que foi testado

No PC: a lógica de pomodoro, reunião, jogos, toque e clima (`tests/host/features_test.cpp`) e o movimento dos gestos do gimbal. **Não testado na placa:** `main.cpp`, `weather.cpp` e `notifier.cpp` (só checados quanto à sintaxe). Teste no hardware, começando por `pomodoro 1 1` e `jogo dado`.
