#pragma once
// toque.h — toque simples, duplo toque e segurar 2 s no BOOT. Puro, testado no PC.
//
// Aprovar um plano da ponte é SEGURAR; duplo toque nunca aprova. Com um plano
// esperando, toques curtos não fazem nada. E um aperto que já estava em curso quando
// o plano chegou (ou venceu) é anulado: só vale segurar depois de ver o plano.
#include "features_logic.h"

namespace toque {

enum class Ev { NADA, SIMPLES, DUPLO, LONGO };

class Detector {
 public:
  static constexpr unsigned long JANELA_MS = 350;   // entre soltar o 1º e apertar o 2º
  static constexpr unsigned long LONGO_MS = 2000;
  static constexpr unsigned long REPIQUE_MS = 30;   // contato instável

  /** plano: há um plano da ponte esperando o botão agora. */
  Ev tick(bool apertado, unsigned long agora, bool plano) {
    if (plano != plano_) {
      plano_ = plano;
      esperandoSegundo_ = false;
      if (estavel_) anulado_ = true;
    }
    if (apertado != bruto_) { bruto_ = apertado; mudou_ = agora; }
    if (bruto_ != estavel_ && agora - mudou_ >= REPIQUE_MS) {
      estavel_ = bruto_;
      if (estavel_) {
        inicio_ = mudou_;
        longoFeito_ = false;
        anulado_ = false;
        segundo_ = esperandoSegundo_;
        esperandoSegundo_ = false;
      } else if (!anulado_ && !longoFeito_ && !plano &&
                 feat::classificarToque(mudou_ - inicio_) == feat::TOQUE_TAPINHA) {
        if (segundo_) return Ev::DUPLO;
        esperandoSegundo_ = true;
        soltou_ = mudou_;
      }
    }
    if (estavel_ && !longoFeito_ && !anulado_ && agora - inicio_ > LONGO_MS) {
      longoFeito_ = true;
      return Ev::LONGO;
    }
    if (esperandoSegundo_ && !bruto_ && agora - soltou_ > JANELA_MS) {
      esperandoSegundo_ = false;
      return Ev::SIMPLES;
    }
    return Ev::NADA;
  }

 private:
  bool bruto_ = false, estavel_ = false, plano_ = false;
  bool longoFeito_ = false, anulado_ = false, segundo_ = false, esperandoSegundo_ = false;
  unsigned long mudou_ = 0, inicio_ = 0, soltou_ = 0;
};

}  // namespace toque
