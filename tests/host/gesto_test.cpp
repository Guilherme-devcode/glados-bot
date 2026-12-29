// gesto_test.cpp — o que cada gesto faz, e o intervalo entre gestos.
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include "gesto_logic.h"

int main() {
  using gesto::Acao;
  assert(gesto::acaoDoGesto(0) == Acao::NADA);
  assert(gesto::acaoDoGesto(9) == Acao::TROCAR_MODO);
  assert(gesto::acaoDoGesto(1) == Acao::CONCORDAR);
  assert(gesto::acaoDoGesto(2) == Acao::CONCORDAR);
  assert(gesto::acaoDoGesto(3) == Acao::CURIOSA);
  assert(gesto::acaoDoGesto(4) == Acao::CURIOSA);
  // Mão girando, nos dois sentidos, deixa ela tonta.
  assert(gesto::acaoDoGesto(7) == Acao::TONTA);
  assert(gesto::acaoDoGesto(8) == Acao::TONTA);
  for (int c : {5, 6, 10, -1}) assert(gesto::acaoDoGesto(c) == Acao::NADA);
  // Nenhum gesto existe que aprove tarefa: a enum nem tem essa ação.
  assert(gesto::podeAceitar(100, 0, false));
  assert(!gesto::podeAceitar(1000, 500, true));
  assert(gesto::podeAceitar(500 + gesto::kIntervaloMs, 500, true));
  std::puts("gesto ok");
  return 0;
}
