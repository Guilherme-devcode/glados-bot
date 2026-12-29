#pragma once
// nlu.h — compreensão de frases em português, 100% local (sem PC, sem rede).
//
// Código puro C++ (sem Arduino): roda no ESP32 e é testado no PC com
// centenas de frases (tests/host/nlu_test.cpp).
//
// Como funciona, em ordem:
//  1. normaliza: minúsculas, sem acento, sem pontuação, "vc"->"voce",
//     "10min"->"10 min", "vinte e cinco"->"25", "meio-dia"->"12:00";
//  2. procura intenções por palavras-chave com sinônimos e tolera 1 erro
//     de digitação em palavras longas ("temporisador", "lembrette");
//  3. extrai os parâmetros: durações ("daqui a uma hora e meia"), horários
//     ("às 7 e meia da noite"), contas ("15% de 200", "raiz de 144"),
//     conversões ("30 celsius em fahrenheit"), listas de opções, datas.
//
// entender() só ENTENDE; quem executa a ação é o main.cpp / offline_assistant.
#include <stddef.h>

namespace nlu {

enum class Tipo {
  NENHUM,
  // tempo
  HORA, DATA, DIAS_ATE,
  TIMER_NOVO, TIMER_STATUS, TIMER_CANCELAR,
  LEMBRETE_NOVO, LEMBRETES_LISTAR, LEMBRETES_LIMPAR,
  CRONOMETRO_INICIAR, CRONOMETRO_PARAR,
  // foco
  POMODORO_INICIAR, POMODORO_PARAR, POMODORO_STATUS,
  REUNIAO_INICIAR, REUNIAO_FIM,
  // contas e utilidades
  CALCULO, CONVERSAO, SORTEIO, ESCOLHER, SENHA,
  // jogos
  JOGO_DADO, JOGO_PPT, JOGO_PARIMPAR, CARA_COROA,
  // mundo
  CLIMA,
  // memória
  NOME_DEFINIR, NOME_PERGUNTAR, APRENDER, MEMORIA_PERGUNTAR, ESQUECER, O_QUE_SABE,
  // controle do robô
  MODO_PET, MODO_WHEATLEY, MODO_GLADOS, OLHAR, PISCAR, EXPRESSAO, BRILHO, GESTO,
  // conversa
  SAUDACAO, DESPEDIDA, OBRIGADO, ELOGIO, INSULTO, QUEM_VOCE, AJUDA,
  COMO_ESTA, AFINIDADE, PIADA, CURIOSIDADE, BOLO
};

// Dados do relógio, se já sincronizou (senão deixe como está: -1).
struct Contexto {
  long segDia = -1;    // segundos desde a meia-noite
  int diaSemana = -1;  // 0 = domingo
  int dia = 0, mes = 0, ano = 0;
};

struct Resultado {
  Tipo tipo = Tipo::NENHUM;
  long seg = 0;          // duração pedida, em segundos (timer, lembrete, reunião...)
  double n1 = 0, n2 = 0; // número do pedido / resultado da conta ou conversão
  int a = -1, b = -1, c = -1;  // parâmetros por tipo (veja nlu.cpp)
  char texto[96] = {0};  // texto livre (rótulo do timer, lembrete, opções...)
  char texto2[48] = {0};
  bool semRelogio = false;  // pediu um horário, mas o relógio não sincronizou
};

bool entender(const char* frase, const Contexto& ctx, Resultado& r);

// Úteis para os testes.
void normalizar(const char* in, char* out, size_t cap);
bool calcular(const char* expressao, double& saida);
const char* nomeUnidade(int u);   // "km", "milhas", "°C"...
const char* nomeTipo(Tipo t);

// Parâmetros por tipo:
//  TIMER_NOVO/LEMBRETE_NOVO: seg = em quanto tempo (0 = sem prazo); texto = rótulo
//  CALCULO: n1 = resultado; texto = a conta como entendida
//  CONVERSAO: n1 = valor, n2 = resultado, a = unidade de origem, b = destino
//  SORTEIO: a..b = faixa; JOGO_DADO: a = faces
//  JOGO_PPT: a = jogada (0 pedra, 1 papel, 2 tesoura, -1 não disse)
//  JOGO_PARIMPAR: a = 0 par / 1 ímpar (-1 não disse), b = número que pôs
//  ESCOLHER: texto = opções separadas por '|'
//  SENHA: a = tamanho
//  DATA: a = deslocamento em dias (0 hoje, 1 amanhã, -1 ontem)
//  DIAS_ATE: a = mês, b = dia (data fixa) | a = 0, b = dia da semana
//  OLHAR: a = 0 esq, 1 dir, 2 cima, 3 baixo, 4 centro
//  EXPRESSAO: texto = nome da emoção em minúsculas (EmotionEngine::porNome entende)
//  BRILHO: a = porcentagem absoluta (ou -1), b = +1/-1 relativo
//  GESTO: a = 0 concordar, 1 negar
//  SAUDACAO: a = 0 oi, 1 dia, 2 tarde, 3 noite
//  APRENDER: texto = chave, texto2 = valor; MEMORIA_PERGUNTAR/ESQUECER: texto = chave
//  NOME_DEFINIR: texto = nome
//  POMODORO_INICIAR: a = minutos de foco (-1 padrão), b = pausa
//  REUNIAO_INICIAR: seg = duração (padrão 30 min)

}  // namespace nlu
