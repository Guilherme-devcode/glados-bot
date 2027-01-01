#include "nlu.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <climits>
using namespace nlu;

struct Caso { const char* frase; Tipo tipo; long seg; int a; const char* texto; double n1; };
#define NA LONG_MIN
#define NAI INT_MIN
#define T(f, tipo) {f, Tipo::tipo, NA, NAI, nullptr, NAN}
#define TS(f, tipo, seg) {f, Tipo::tipo, seg, NAI, nullptr, NAN}
#define TA(f, tipo, a) {f, Tipo::tipo, NA, a, nullptr, NAN}
#define TX(f, tipo, txt) {f, Tipo::tipo, NA, NAI, txt, NAN}
#define TSX(f, tipo, seg, txt) {f, Tipo::tipo, seg, NAI, txt, NAN}
#define TN(f, tipo, n) {f, Tipo::tipo, NA, NAI, nullptr, n}

static const Caso casos[] = {
  // --- hora / data ---
  T("que horas são?", HORA), T("Que horas sao", HORA), T("me diz as horas", HORA), T("qual a hora agora", HORA),
  T("sabe as horas?", HORA), T("hora", HORA), T("que hora é", HORA), T("vc sabe que horas são", HORA),
  TA("que dia é hoje?", DATA, 0), TA("que dia é amanhã", DATA, 1), TA("que dia foi ontem", DATA, -1),
  TA("que dia vai ser depois de amanhã", DATA, 2), TA("em que dia estamos", DATA, 0), TA("qual a data de hoje", DATA, 0),
  TA("que dia da semana é hoje", DATA, 0), TA("que mês estamos", DATA, 0), TA("em que ano estamos", DATA, 0),
  TA("que dia será daqui a 10 dias", DATA, 10),
  // --- dias até ---
  T("quantos dias faltam para o natal", DIAS_ATE), T("quanto falta pro natal", DIAS_ATE), T("quantos dias faltam pra sexta", DIAS_ATE),
  T("quantos dias faltam para o ano novo", DIAS_ATE), T("quantos dias faltam para 25/12", DIAS_ATE),
  T("quantos dias faltam para dia 10 de março", DIAS_ATE), T("falta quanto pro reveillon", DIAS_ATE),
  // --- timers ---
  TS("timer 5 minutos", TIMER_NOVO, 300), TS("timer de 10 minutos", TIMER_NOVO, 600), TS("coloca um timer de dez minutos", TIMER_NOVO, 600),
  TS("me avisa daqui a 20 minutos", TIMER_NOVO, 1200), TS("alarme em meia hora", TIMER_NOVO, 1800),
  TS("timer de uma hora e meia", TIMER_NOVO, 5400), TS("timer 1h30", TIMER_NOVO, 5400), TS("temporizador 90 segundos", TIMER_NOVO, 90),
  TS("cria um timer de vinte e cinco minutos", TIMER_NOVO, 1500), TS("timer 2 horas e 15 minutos", TIMER_NOVO, 8100),
  TS("timer 45min", TIMER_NOVO, 2700), TS("me chama em 3 minutos", TIMER_NOVO, 180), TS("alarme de trinta segundos", TIMER_NOVO, 30),
  TSX("timer de 10 minutos para o macarrão", TIMER_NOVO, 600, "macarrao"), TSX("coloca um timer pro bolo de 40 minutos", TIMER_NOVO, 2400, "bolo"),
  TS("timer duas horas", TIMER_NOVO, 7200), TS("temporisador de 5 minutos", TIMER_NOVO, 300),
  TS("me acorda às 7", TIMER_NOVO, 75600), TS("alarme para as 14:30", TIMER_NOVO, 16200), TS("alarme às 10 e meia", TIMER_NOVO, 1800),
  TS("me acorda as 6 da manhã", TIMER_NOVO, 72000), TS("alarme as 11 da noite", TIMER_NOVO, 46800), TS("alarme ao meio dia", TIMER_NOVO, 7200),
  T("quanto tempo falta pro timer", TIMER_STATUS), T("status do timer", TIMER_STATUS), T("cadê o timer", TIMER_STATUS), T("falta quanto no alarme", TIMER_STATUS),
  T("cancela o timer", TIMER_CANCELAR), T("para o alarme", TIMER_CANCELAR), T("desliga o timer", TIMER_CANCELAR), T("apaga o alarme", TIMER_CANCELAR),
  // --- lembretes ---
  TSX("me lembra de tomar água", LEMBRETE_NOVO, 0, "tomar agua"), TSX("lembrete comprar pão", LEMBRETE_NOVO, 0, "comprar pao"),
  TSX("me lembra de ligar pro João daqui a 1 hora", LEMBRETE_NOVO, 3600, "ligar para joao"),
  TSX("me lembra em 15 minutos de tirar o bolo", LEMBRETE_NOVO, 900, "tirar o bolo"), TSX("cria um lembrete para reunião às 15h", LEMBRETE_NOVO, 18000, "reuniao"),
  TSX("anota comprar leite", LEMBRETE_NOVO, 0, "comprar leite"), TSX("me lembra de beber água em meia hora", LEMBRETE_NOVO, 1800, "beber agua"),
  T("meus lembretes", LEMBRETES_LISTAR), T("quais são meus lembretes", LEMBRETES_LISTAR), T("mostra os lembretes", LEMBRETES_LISTAR),
  T("lista as tarefas", LEMBRETES_LISTAR), T("o que eu tenho na agenda", LEMBRETES_LISTAR),
  T("apaga os lembretes", LEMBRETES_LIMPAR), T("limpa a agenda", LEMBRETES_LIMPAR), T("remove todos os lembretes", LEMBRETES_LIMPAR),
  // --- cronômetro ---
  T("iniciar cronômetro", CRONOMETRO_INICIAR), T("cronometro", CRONOMETRO_INICIAR), T("começa o cronômetro", CRONOMETRO_INICIAR),
  T("para o cronômetro", CRONOMETRO_PARAR), T("quanto deu no cronômetro", CRONOMETRO_PARAR),
  // --- pomodoro / reunião ---
  T("pomodoro", POMODORO_INICIAR), TA("pomodoro 25 5", POMODORO_INICIAR, 25), TA("começa um pomodoro de 50 minutos", POMODORO_INICIAR, 50),
  TA("pomodoro de vinte e cinco minutos com pausa de cinco", POMODORO_INICIAR, 25), T("para o pomodoro", POMODORO_PARAR), T("cancela o pomodoro", POMODORO_PARAR),
  T("quanto falta pro fim do pomodoro", POMODORO_STATUS), T("status do pomodoro", POMODORO_STATUS), T("modo foco", POMODORO_INICIAR),
  TS("reunião de 30 minutos", REUNIAO_INICIAR, 1800), TS("vou entrar em uma reunião de uma hora", REUNIAO_INICIAR, 3600), TS("modo silêncio por 45 minutos", REUNIAO_INICIAR, 2700),
  TS("fica quieta", REUNIAO_INICIAR, 1800), T("a reunião acabou", REUNIAO_FIM), T("reunião fim", REUNIAO_FIM), T("pode falar", REUNIAO_FIM) ,
  // --- contas ---
  TN("quanto é 12 vezes 8", CALCULO, 96), TN("quanto é 2+3", CALCULO, 5), TN("quanto é dois mais dois", CALCULO, 4), TN("calcula 100 dividido por 4", CALCULO, 25),
  TN("quanto é 15% de 200", CALCULO, 30), TN("quanto é 20 por cento de 150", CALCULO, 30), TN("raiz de 144", CALCULO, 12), TN("quanto é a raiz quadrada de 81", CALCULO, 9),
  TN("5 ao quadrado", CALCULO, 25), TN("quanto é 2 elevado a 10", CALCULO, 1024), TN("metade de 50", CALCULO, 25), TN("quanto é o dobro de 21", CALCULO, 42),
  TN("quanto é 10 - 3", CALCULO, 7), TN("12 x 8", CALCULO, 96), TN("quanto é 7 vezes 6", CALCULO, 42), TN("quanto é 3,5 mais 1,5", CALCULO, 5),
  TN("quanto é (2+3)*4", CALCULO, 20), TN("quanto é 100 menos 30 menos 20", CALCULO, 50), TN("quanto é 1000 dividido por 8", CALCULO, 125),
  TN("quanto é dez vezes dez", CALCULO, 100), TN("quanto é cem mais cinquenta", CALCULO, 150), TN("calcule 9*9", CALCULO, 81), TN("quanto é 2 mais 3 vezes 4", CALCULO, 14),
  TN("quanto é 50% de 80", CALCULO, 40), TN("3 vezes 3", CALCULO, 9), TN("mil mais duzentos", CALCULO, 1200), TN("quanto é 18 dividido por 4", CALCULO, 4.5),
  // --- conversões ---
  TX("converte 10 km para milhas", CONVERSAO, nullptr), T("quantas milhas são 10 km", CONVERSAO), T("30 celsius em fahrenheit", CONVERSAO), T("quantos graus fahrenheit são 30 celsius", CONVERSAO),
  T("converte 100 f para c", CONVERSAO), T("5 milhas em km", CONVERSAO), T("2 kg em libras", CONVERSAO), T("quantos pés tem 3 metros", CONVERSAO), T("20 c em f", CONVERSAO),
  T("quantos quilos são 150 libras", CONVERSAO), T("10 polegadas em cm", CONVERSAO),
  // --- jogos e sorteios ---
  TA("joga um dado", JOGO_DADO, 6), TA("rola um d20", JOGO_DADO, 20), TA("role um dado de 12 lados", JOGO_DADO, 12), TA("jogar dado", JOGO_DADO, 6), TA("d6", JOGO_DADO, 6),
  TA("pedra papel tesoura", JOGO_PPT, -1), TA("jokenpo pedra", JOGO_PPT, 0), TA("vamos jogar jokenpô, eu vou de tesoura", JOGO_PPT, 2), TA("eu jogo papel", JOGO_PPT, NAI),
  TA("par ou ímpar", JOGO_PARIMPAR, -1), TA("par ou ímpar eu sou par e boto 3", JOGO_PARIMPAR, 0), TA("vamos jogar par ou impar, sou impar 5", JOGO_PARIMPAR, 1),
  T("cara ou coroa", CARA_COROA), T("joga uma moeda", CARA_COROA),
  TA("sorteie um número de 1 a 10", SORTEIO, 1), TA("sorteia um numero entre 5 e 20", SORTEIO, 5), TA("numero aleatorio", SORTEIO, 1), TA("sorteia até 50", SORTEIO, 1),
  TX("escolhe entre pizza e hambúrguer", ESCOLHER, "pizza|hamburguer"), TX("pizza ou hambúrguer, qual é melhor", ESCOLHER, "pizza|hamburguer"),
  TX("decide entre sair ou ficar em casa", ESCOLHER, "sair|ficar em casa"), TX("sorteia entre joão, maria e pedro", ESCOLHER, nullptr),
  TA("gera uma senha de 20 caracteres", SENHA, 20), TA("cria uma senha forte", SENHA, 16), TA("senha aleatória", SENHA, 16),
  // --- clima ---
  T("clima", CLIMA), T("vai chover hoje?", CLIMA), T("como está o tempo", CLIMA), T("qual a previsão do tempo", CLIMA), T("tá frio lá fora?", CLIMA), T("qual a temperatura", CLIMA),
  // --- memória ---
  TX("meu nome é Guilherme", NOME_DEFINIR, "guilherme"), TX("me chamo Ana", NOME_DEFINIR, "ana"), TX("pode me chamar de Gui", NOME_DEFINIR, "gui"),
  T("qual é o meu nome", NOME_PERGUNTAR), T("como eu me chamo", NOME_PERGUNTAR), T("o que você sabe sobre mim", O_QUE_SABE),
  TX("lembre que minha comida favorita é pizza", APRENDER, "comida favorita"), TX("aprenda que meu time é o Fortaleza", APRENDER, "time"),
  TX("qual é a minha comida favorita", MEMORIA_PERGUNTAR, "comida favorita"), TX("qual é meu time", MEMORIA_PERGUNTAR, "time"),
  TX("esquece minha comida favorita", ESQUECER, "comida favorita"),
  // --- controle ---
  T("modo pet", MODO_PET), T("vira pet", MODO_PET), T("modo wheatley", MODO_WHEATLEY), T("modo glados", MODO_GLADOS), T("volta ao normal", MODO_GLADOS),
  TA("olha pra esquerda", OLHAR, 0), TA("olha para a direita", OLHAR, 1), TA("olha pra cima", OLHAR, 2), TA("olhe pra baixo", OLHAR, 3), TA("olha pra frente", OLHAR, 4),
  T("pisca", PISCAR), T("pisque pra mim", PISCAR),
  TX("fica brava", EXPRESSAO, "brava"), TX("faz cara de feliz", EXPRESSAO, "feliz"), TX("fica sonolenta", EXPRESSAO, "sonolenta"), TX("mostre uma expressão de surpresa", EXPRESSAO, "surpresa"),
  TX("fica triste", EXPRESSAO, "triste"), TX("faz cara de desconfiada", EXPRESSAO, "desconfiada"), TX("fica apaixonada", EXPRESSAO, "apaixonada"), TX("fica tonta", EXPRESSAO, "tonta"),
  TX("fica assustada", EXPRESSAO, "assustada"), TX("faz cara de susto", EXPRESSAO, "assustada"), TX("faz cara de convencida", EXPRESSAO, "convencida"), TX("faz cara de envergonhada", EXPRESSAO, "envergonhada"), TX("fica maravilhada", EXPRESSAO, "maravilhada"), TX("fica carinhosa", EXPRESSAO, "carinhosa"),
  TA("aumenta o brilho", BRILHO, NAI), TA("brilho 30", BRILHO, 30), TA("diminui o brilho", BRILHO, NAI), TA("brilho máximo", BRILHO, 100),
  TA("concorda comigo", GESTO, 0), TA("diz que não", GESTO, 1), 
  // --- conversa ---
  TA("oi", SAUDACAO, 0), TA("bom dia", SAUDACAO, 1), TA("boa tarde", SAUDACAO, 2), TA("boa noite", SAUDACAO, 3), TA("e aí glados", SAUDACAO, 0), TA("oi glados tudo bem", COMO_ESTA, NAI),
  T("tchau", DESPEDIDA), T("até mais", DESPEDIDA), T("vou dormir", DESPEDIDA), T("flw", DESPEDIDA),
  T("obrigado", OBRIGADO), T("valeu", OBRIGADO), T("vlw glados", OBRIGADO), T("muito obrigada", OBRIGADO),
  T("você é ótima", ELOGIO), T("vc é incrível", ELOGIO), T("te amo", ELOGIO), T("parabéns", ELOGIO),
  T("você é burra", INSULTO), T("cala a boca", INSULTO), T("você é inútil", INSULTO), T("vc é chata", INSULTO),
  T("quem é você", QUEM_VOCE), T("como você se chama", QUEM_VOCE), T("se apresente", QUEM_VOCE),
  T("o que você sabe fazer", AJUDA), T("ajuda", AJUDA), T("quais são os comandos", AJUDA),
  T("como você está", COMO_ESTA), T("tudo bem?", COMO_ESTA), T("como vai", COMO_ESTA),
  T("você gosta de mim", AFINIDADE), T("conta uma piada", PIADA), T("me faz rir", PIADA), T("me conta uma curiosidade", CURIOSIDADE), T("você sabia?", CURIOSIDADE),
  T("e o bolo", BOLO),
  // --- segunda leva (frases novas, regressão) ---
  T("glados, você pode me dizer que horas são por favor?", HORA), T("oi glados, que horas são", HORA), TS("coloca 15 minutos no timer", TIMER_NOVO, 900),
  TS("timer pra 3 minutos", TIMER_NOVO, 180), TS("inicia um timer de 1 minuto e 30 segundos", TIMER_NOVO, 90), TS("me avisa quando der 5 minutos", TIMER_NOVO, 300),
  TN("quanto e 2x3", CALCULO, 6), TN("quanto é 1 + 1", CALCULO, 2), TN("quanto é cinco vezes cinco", CALCULO, 25), TN("me fala quanto é 9 vezes 9", CALCULO, 81),
  TSX("me lembra de tomar remédio às 8 da noite", LEMBRETE_NOVO, 36000, "tomar remedio"), TSX("me lembra amanhã de ligar pro dentista", LEMBRETE_NOVO, 82800, "ligar para dentista"),
  TX("adiciona leite na lista", LEMBRETE_NOVO, "leite"), TSX("cronômetro 5 minutos", TIMER_NOVO, 300, nullptr), T("vc lembra do meu nome", NOME_PERGUNTAR),
  T("quantos graus tem lá fora", CLIMA), TA("escolhe um número entre 1 e 5", SORTEIO, 1), TX("entre o gato e o cachorro qual voce prefere", ESCOLHER, "gato|cachorro"),
  TA("olha pra mim", OLHAR, 4), TA("dado de 20", JOGO_DADO, 20), TA("d12", JOGO_DADO, 12), T("hoje é sexta?", DATA), T("tem lembretes?", LEMBRETES_LISTAR),
  T("converte 5 libras pra kg", CONVERSAO), T("quantos km são 10 milhas", CONVERSAO), T("25 graus celsius em fahrenheit", CONVERSAO),
  T("boa noite glados, vou dormir", DESPEDIDA), TA("bom dia glados", SAUDACAO, 1), T("brigado", OBRIGADO), TA("muda o brilho pra 50", BRILHO, 50),
  T("tá quente hoje?", CLIMA), T("e aí, tudo bem?", COMO_ESTA), T("pisca duas vezes", PISCAR),
  // --- tolerância a erros de digitação ---
  TS("temporisador de 5 minutos", TIMER_NOVO, 300), TS("tempoizador 5 min", TIMER_NOVO, 300), T("pomodoro", POMODORO_INICIAR), T("cronomentro", CRONOMETRO_INICIAR),
  T("lembretes", LEMBRETES_LISTAR),
};

static bool dentro(const char* txt, const char* sub) { return strstr(txt, sub) != nullptr; }

int main(int argc, char** argv) {
  Contexto ctx; ctx.segDia = 36000; ctx.diaSemana = 1; ctx.dia = 7; ctx.mes = 12; ctx.ano = 2026;
  int falhas = 0, total = (int)(sizeof(casos) / sizeof(casos[0]));
  for (const Caso& c : casos) {
    Resultado r;
    bool ok = entender(c.frase, ctx, r);
    bool bom = ok && r.tipo == c.tipo;
    if (bom && c.seg != NA && r.seg != c.seg) bom = false;
    if (bom && c.a != NAI && r.a != c.a) bom = false;
    if (bom && c.texto && !dentro(r.texto, c.texto)) bom = false;
    if (bom && !std::isnan(c.n1) && !(std::fabs(r.n1 - c.n1) < 1e-6)) bom = false;
    if (!bom) {
      falhas++;
      printf("FALHOU: \"%s\"\n   esperado %s seg=%ld a=%d texto=%s n1=%g\n   obtido   %s seg=%ld a=%d texto=\"%s\" n1=%g\n", c.frase, nomeTipo(c.tipo),
             c.seg == NA ? -1L : c.seg, c.a == NAI ? -999 : c.a, c.texto ? c.texto : "-", c.n1, ok ? nomeTipo(r.tipo) : "(nada)", r.seg, r.a, r.texto, r.n1);
    }
  }
  // frases que NÃO devem ser entendidas como comando
  const char* nada[] = {"o gato subiu no telhado", "qual a capital da frança", "explique a teoria da relatividade", "escreva um poema sobre o mar",
                        "o meu cachorro come ração", "vamos falar de futebol", "me ajuda com meu código", "o que é um pomodoro", "que dia é meu aniversário", "a reunião foi ótima",
                        "não fica brava", "estou triste", "não fica triste", "faz a conta pra mim", "que horas são em tóquio", "quanto custa um carro", "tem um bug no meu código", "o deploy falhou",
                        "quanto é a conta do restaurante", "estou com sono", "hoje o dia foi péssimo", "vou comprar pão", "quem foi dom pedro"};
  for (const char* f : nada) {
    Resultado r;
    if (entender(f, ctx, r)) { falhas++; printf("FALSO POSITIVO: \"%s\" -> %s\n", f, nomeTipo(r.tipo)); }
  }
  printf("%d/%d casos, %d falhas\n", total - falhas, total, falhas);
  (void)argc; (void)argv;
  return falhas ? 1 : 0;
}
