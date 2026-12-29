#pragma once
// gesto_logic.h — o que cada gesto do PAJ7620U2 faz. Sem Arduino: roda no
// teste de PC (tests/host/gesto_test.cpp).
//
// Os códigos seguem o enum Gesture da RevEng_PAJ7620 (0 = nada, 1 = cima,
// 2 = baixo, 3 = esquerda, 4 = direita, 5 = frente, 6 = trás, 7 = horário,
// 8 = anti-horário, 9 = aceno).
//
// Regra de segurança: nenhum gesto aprova tarefa da ponte. Aprovar é só
// segurar o botão BOOT, de propósito, com a mão na placa.

namespace gesto {

enum class Acao { NADA, TROCAR_MODO, CONCORDAR, CURIOSA, TONTA };

inline Acao acaoDoGesto(int codigo) {
  switch (codigo) {
    case 9: return Acao::TROCAR_MODO;  // aceno
    case 1:
    case 2: return Acao::CONCORDAR;    // cima / baixo
    case 3:
    case 4: return Acao::CURIOSA;      // esquerda / direita
    case 7:
    case 8: return Acao::TONTA;        // mão girando, para qualquer lado
    default: return Acao::NADA;        // frente e trás: ignorados
  }
}

// Intervalo mínimo entre dois gestos aceitos, para um aceno longo não
// virar três trocas de modo.
constexpr unsigned long kIntervaloMs = 1200;

inline bool podeAceitar(unsigned long agora, unsigned long ultimoAceito, bool jaAceitou) {
  return !jaAceitou || agora - ultimoAceito >= kIntervaloMs;
}

}  // namespace gesto
