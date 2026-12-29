#pragma once
// features_logic.h — lógica pura (sem Arduino) das funções do robô:
// pomodoro, modo reunião, jogos e classificação do toque no botão.
// Fica separada para ser testada no PC (tests/host/features_test.cpp).
#include <stdint.h>

namespace feat {

// ---------- Pomodoro ----------
// 4 focos seguidos -> pausa longa. Chame tick(now) sempre; ele devolve o
// evento que acabou de acontecer (ou NENHUM).
struct Pomodoro {
  enum Fase { PARADO, FOCO, PAUSA, PAUSA_LONGA };
  enum Evento { NENHUM, INICIO_FOCO, INICIO_PAUSA, INICIO_PAUSA_LONGA };
  Fase fase = PARADO;
  unsigned long fimFase = 0;
  unsigned focoMin = 25, pausaMin = 5, longaMin = 15;
  unsigned focosFeitos = 0;  // focos concluídos desde que começou
  unsigned focosNoCiclo = 0;

  Evento start(unsigned long now, unsigned foco = 25, unsigned pausa = 5) {
    if (foco < 1) foco = 1;
    if (pausa < 1) pausa = 1;
    focoMin = foco; pausaMin = pausa;
    focosFeitos = 0; focosNoCiclo = 0;
    fase = FOCO; fimFase = now + focoMin * 60000UL;
    return INICIO_FOCO;
  }
  void stop() { fase = PARADO; }
  bool ativo() const { return fase != PARADO; }
  unsigned restanteSeg(unsigned long now) const {
    return (ativo() && now < fimFase) ? (unsigned)((fimFase - now) / 1000) : 0;
  }
  // Quanto falta da fase, 1 no começo e 0 no fim; -1 parado. Vai no anel de foco.
  float fracaoRestante(unsigned long now) const {
    if (!ativo()) return -1.0f;
    if (now >= fimFase) return 0.0f;
    const unsigned min = fase == FOCO ? focoMin : fase == PAUSA ? pausaMin : longaMin;
    const float f = (float)(fimFase - now) / (min * 60000.0f);
    return f > 1.0f ? 1.0f : f;
  }
  Evento tick(unsigned long now) {
    if (!ativo() || now < fimFase) return NENHUM;
    if (fase == FOCO) {
      focosFeitos++; focosNoCiclo++;
      if (focosNoCiclo >= 4) {
        focosNoCiclo = 0; fase = PAUSA_LONGA; fimFase = now + longaMin * 60000UL;
        return INICIO_PAUSA_LONGA;
      }
      fase = PAUSA; fimFase = now + pausaMin * 60000UL;
      return INICIO_PAUSA;
    }
    fase = FOCO; fimFase = now + focoMin * 60000UL;
    return INICIO_FOCO;
  }
};

// ---------- Modo reunião ----------
struct Reuniao {
  bool ativa = false;
  unsigned long fim = 0;
  void start(unsigned long now, unsigned minutos) { ativa = true; fim = now + (minutos ? minutos : 30) * 60000UL; }
  void stop() { ativa = false; }
  // true uma vez, quando o tempo acaba.
  bool tick(unsigned long now) {
    if (ativa && now >= fim) { ativa = false; return true; }
    return false;
  }
};

// ---------- Jogos ----------
// 0 pedra, 1 papel, 2 tesoura. Devolve 1 se o jogador ganha, -1 se perde, 0 empate.
inline int ppt(int jogador, int robo) {
  if (jogador == robo) return 0;
  return ((jogador - robo + 3) % 3 == 1) ? 1 : -1;
}
// Par ou ímpar: jogador escolhe (0 par, 1 ímpar) e põe n; robô põe m. 1 jogador ganha, -1 perde.
inline int parImpar(int escolha, int n, int m) {
  int soma = n + m;
  bool par = (soma % 2) == 0;
  return ((escolha == 0) == par) ? 1 : -1;
}

// ---------- Toque no botão ----------
enum Toque { TOQUE_NENHUM, TOQUE_TAPINHA, TOQUE_LONGO };
// Classifica uma pressão pela duração (ms): <40 ruído, <700 tapinha, >=2000 longo.
inline Toque classificarToque(unsigned long duracao) {
  if (duracao < 40) return TOQUE_NENHUM;
  if (duracao < 700) return TOQUE_TAPINHA;
  if (duracao >= 2000) return TOQUE_LONGO;
  return TOQUE_NENHUM;
}

// ---------- Madrugada ----------
inline bool ehMadrugada(int hora) { return hora >= 0 && hora < 5; }

// ---------- Brilho da tela ----------
// O usuário escolhe `pct`; dormindo ou de madrugada a tela só escurece, nunca
// passa do escolhido.
inline int brilhoAlvo(int pct, bool dormindo, bool madrugada) {
  const int teto = dormindo ? 10 : (madrugada ? 40 : 100);
  return pct < teto ? pct : teto;
}

// ---------- Clima (código WMO da Open-Meteo -> ícone) ----------
inline const char* iconeClima(int codigo) {
  if (codigo == 0 || codigo == 1) return "sol";
  if (codigo == 2 || codigo == 3 || codigo == 45 || codigo == 48) return "nublado";
  if ((codigo >= 51 && codigo <= 67) || (codigo >= 80 && codigo <= 82)) return "chuva";
  if (codigo >= 95) return "raio";
  if (codigo >= 71 && codigo <= 77) return "nuvem";
  return "nublado";
}

}  // namespace feat
