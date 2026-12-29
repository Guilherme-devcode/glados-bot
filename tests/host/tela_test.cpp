// Tela comprimida: vai e volta igual, cabe no limite, e o quadro parado custa quase nada.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "tela_codec.h"
static bool abrir(const uint8_t* e, size_t n, uint8_t* t) {
  size_t i = 0, p = 0;
  while (i < n) {
    const uint8_t c = e[i++];
    if (c >= 128) p += c - 126; else for (int k = 0; k <= c; k++) { if (p >= tela::TAM || i >= n) return false; t[p++] ^= e[i++]; }
  }
  return p == tela::TAM;
}
#define OK(c) do { if (!(c)) { printf("FALHOU linha %d: %s\n", __LINE__, #c); return 1; } } while (0)
int main() {
  static uint8_t antes[1024], agora[1024], volta[1024], s[tela::MAX + 8];
  srand(5);
  for (int r = 0; r < 4000; r++) {
    const int cheio = r % 5;
    for (int i = 0; i < 1024; i++) agora[i] = cheio == 0 ? rand() : cheio == 1 ? (rand() % 2 ? rand() : 0) : cheio == 2 ? (rand() % 90 ? antes[i] : rand()) : cheio == 3 ? 0 : 0xFF;
    memset(s, 0xAA, sizeof s);
    size_t n = tela::comprimir(agora, r % 7 ? antes : nullptr, s);
    OK(n <= tela::MAX); OK(s[tela::MAX] == 0xAA);
    if (!(r % 7)) memset(volta, 0, 1024);
    OK(abrir(s, n, volta)); OK(!memcmp(volta, agora, 1024));
    memcpy(antes, agora, 1024);
  }
  OK(tela::comprimir(agora, antes, s) <= 16);
  memset(agora, 0, 1024); agora[0] = 1; agora[5] = 7; agora[1023] = 255;
  size_t n = tela::comprimir(agora, nullptr, s);
  printf("tela ok; vetor: "); for (size_t i = 0; i < n; i++) printf("%02x", s[i]); puts("");
}
