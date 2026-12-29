#pragma once
// icons.h — ícones animados que ocupam o lugar do olho.
//
// Cada ícone é um bloco de código curto em data/icons.txt (dialeto comum a
// C++ e JS). O gerador (tools/gen_icons.py) cria icons_data.h, e a prévia
// usa o mesmo desenho. Para criar um ícone novo, basta escrever o bloco.
#include <Adafruit_SSD1306.h>

namespace icons {

int count();
const char* name(int id);
unsigned defaultMs(int id);
int find(const char* nomeOuApelido);  // -1 se não existir

// Segundos desde a meia-noite (para o ícone de relógio); -1 = desconhecido.
void setClock(float secs);
float clockNow();            // usa o relógio do sistema se já sincronizou
void setClockOverride(float secs);  // para testes no PC

// Quanto a boca dos bichos está aberta agora, 0..1.
void setVoz(float v);

// Desenha o ícone `id`, t segundos depois de aparecer, com centro (cx,cy) e escala s.
void draw(Adafruit_SSD1306* d, int id, float t, float cx, float cy, float s);

// Texto 3x5 (A-Z, 0-9 e alguns símbolos). Acentos viram letras simples.
void sanitize(const char* in, char* out, int cap);
// Mostra `nchars` caracteres do texto (efeito máquina de escrever) no painel
// x0..x1, centralizado em yc. Texto curto (até 7) sai grande; o resto, quebrado em linhas.
void drawLabel(Adafruit_SSD1306* d, const char* text, int nchars, int x0, int x1, int yc);
int labelLen(const char* text);

}  // namespace icons
