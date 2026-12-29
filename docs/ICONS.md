# Ícones no lugar do olho

De vez em quando o olho pisca, **some** e dá lugar a um ícone animado (agenda, troféu, PR…). Depois o olho reabre. São 52 ícones prontos (15 são animais) e dá para criar quantos quiser.

## Quando aparecem

| Gatilho | Ícone |
|---|---|
| `lembrete <texto>` / `lembretes` | `agenda` (+ texto) |
| `que horas são` | `relogio` (hora real, se o Wi-Fi sincronizou) |
| `timer 5 minutos` → começa / termina | `timer` / `sino` |
| Palavras de dev: bug, commit, PR, deploy, build, café | `bug`, `commit`, `pr`, `foguete`, `engrenagem`, `cafe` |
| A cada 25 conversas | `trofeu` ("N conversas") |
| Afinidade passa de 20 | `coracao` |
| Sozinha, a cada 5–15 min (se estiver quieta) | `sol`/`cafe`/`lua` conforme a hora, ou `lampada`, `estrela`, `musica`… |
| `POST /notify` assinado ou novo PR no GitHub | o ícone pedido / `pr` |
| Serial: `icone <nome> [texto]` | qualquer um |

No modo pet (dois olhinhos) os ícones ficam de fora; no Wheatley, aparecem. Pedidos simultâneos entram numa fila de 4.

## Comandos no Serial

```
icones                      lista os nomes
icone trofeu                mostra um ícone
icone agenda reuniao 15h    com texto ao lado (A–Z, 0–9, sem acento)
demo icones                 passa todos, um por um
```

Cada ícone aceita apelidos (`conquista`, `pull`, `calendario`…): veja a segunda coluna em `data/icons.txt`.

## Animais

Os ícones `bicho_*` (`bicho_cachorro`, `bicho_gato`, `bicho_galo`...) só aparecem a pedido: imitação pelo app ou por voz, e despertador. Nunca entram nos ícones espontâneos. Valem também no modo pet.

A boca usa `voz()`, de 0 a 1: segue o som que sai da placa, em relação ao trecho mais alto. Se o som sai pelo PC, ela abre e fecha sozinha por 3 segundos.

## Notificações de fora

Em `secrets.h`:

```c
#define GITHUB_REPO  "Guilherme-devcode/glados-bot"   // opcional
```

O `POST /notify` só aceita avisos assinados com a chave da ponte (`npm run parear` no PC, `ponte chave <hex>` no robô). O script assina e envia:

```bash
python3 tools/notificar.py <ip-do-robo> --icone foguete --texto "deploy ok"
```

Em um workflow do GitHub Actions é a mesma chamada, mas o robô precisa estar acessível na sua rede (Actions roda na nuvem; use um runner local ou um script seu). `GITHUB_REPO` faz o robô consultar os PRs abertos a cada 2 min e mostrar `pr` quando surge um número novo.

> O código de rede (`notifier.cpp`, `main.cpp`) foi escrito sem acesso à placa: compila no PlatformIO, mas **teste no hardware**. O motor de desenho dos ícones e do olho foi verificado no PC (quadros C++ × prévia JS iguais, com no máximo 1 px de arredondamento).

## Criar um ícone novo

Adicione um bloco em `data/icons.txt` e rode `python3 tools/gen_icons.py`. Ele gera o C++ do firmware **e** o JS da prévia a partir do mesmo texto.

```
@icon alvo2 | apelido1,apelido2 | 3000
dc(0.0f, 0.0f, 20.0f);
fc(0.0f, 0.0f, 6.0f * spring(ph(t, 0.0f, 0.5f)));
@end
```

- Coordenadas centradas em (0,0); o desenho cabe em ±28. `t` = segundos desde que o ícone entrou.
- Primitivas: `fc/dc/kc` (círculo cheio/contorno/apaga), `fr/dr/kr` (retângulo), `ln/kl/tl/tk` (linha, apaga, grossa), `ft/kt` (triângulo), `dp` (pixel), `tx/kx` (texto 3×5), `rt(ang, px, py)` (gira o que vem depois), `zm(f)` (escala).
- Ajudantes: `clamp01 lerp ease ph(t,a,b) spring(u) rnd01(i) fract clk() voz()`.
- Use `float` e sufixo `f` nos números (o ESP32-S3 só tem FPU de precisão simples); o gerador recusa `double`, `(int)`, `String` e afins.

Veja todos em `simulator/faces_preview.html` (seção "Ícones no lugar do olho"; passe o mouse para animar, toque para ver no olho).
