#pragma once
// tela_codec.h — a tela do OLED em poucos bytes, para o app espelhar. Sem Arduino: testado no PC.
//
// O quadro vai como XOR contra o anterior (ou contra tela apagada, no quadro-chave), em trechos:
//   n < 128: n+1 bytes literais seguem;  n >= 128: n-126 zeros.
#include <cstddef>
#include <cstdint>

namespace tela {
constexpr size_t TAM = 1024;             // 128x64, 1 bit, no formato do SSD1306
constexpr size_t MAX = TAM + TAM / 128 + 1;
constexpr size_t CABECALHO = 6, HMAC = 32;
constexpr uint8_t TIPO = 0x54;           // 'T': [tipo][seq u32 BE][chave 0/1][trechos][hmac]

inline size_t comprimir(const uint8_t* agora, const uint8_t* antes, uint8_t* saida) {
  auto x = [&](size_t i) -> uint8_t { return antes ? agora[i] ^ antes[i] : agora[i]; };
  size_t i = 0, n = 0;
  while (i < TAM) {
    size_t z = 0;
    while (i + z < TAM && z < 129 && x(i + z) == 0) z++;
    if (z >= 2) { saida[n++] = (uint8_t)(z + 126); i += z; continue; }
    const size_t marca = n++;
    size_t k = 0;
    while (i < TAM && k < 128 && !(i + 1 < TAM && x(i) == 0 && x(i + 1) == 0)) { saida[n++] = x(i++); k++; }
    saida[marca] = (uint8_t)(k - 1);
  }
  return n;
}
}  // namespace tela
