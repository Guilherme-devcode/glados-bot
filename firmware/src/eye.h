#pragma once
// eye.h — o olho da GLaDOS no OLED 128x64 (monocromático).
//
// O rosto é um conjunto de PARÂMETROS contínuos (pálpebras, raiva,
// sobrancelha, pupila, tamanho, olhar). Cada humor define alvos; os
// parâmetros chegam neles por molas amortecidas, então toda troca de
// rosto é um movimento suave, com um leve "arrasto" no fim, em vez de
// um corte. A piscada fecha o olho inteiro (anel e íris) e abre mais
// devagar do que fecha. Tudo é não bloqueante: nenhum delay().
//
// Por cima do humor há uma camada de ATIVIDADE (ouvindo, pensando,
// falando): cada estado tem uma intensidade 0..1 com a sua mola, e o rosto
// soma as três. Trocar de estado no meio do caminho só muda os alvos, então
// não há salto.
//
// O mesmo motor roda na prévia (simulator/faces_preview.html); se
// mudar constantes aqui, mude lá também.
#include <Adafruit_SSD1306.h>
#include "config.h"
#include "icons.h"

enum class EyeExpression {
  NORMAL,
  BRAVA,
  SONO,
  SURPRESA,
  FELIZ,
  CURIOSA,
  ENTEDIADA,
  CARINHOSA,
  TRISTE,
  DESCONFIADA,
  APAIXONADA,
  TONTA,
  ASSUSTADA,
  CONVENCIDA,
  FESTEIRA,      // chapéu de festa e confete: parabéns
  RINDO,         // olho apertado, sacudindo
  MARAVILHADA,   // estrela na pupila
  DESCOLADA,     // óculos escuros
  CHOROSA,       // lágrimas dos dois lados
  ENVERGONHADA,  // bochechas riscadas, olhar fugindo
  DORMINDO  // soneca: olho fechado e "Z" subindo; sem piscada nem olhar vago
};

// O que ela está fazendo agora. Não mexe no humor: soma um gesto a ele.
//   OUVINDO:  anel fino fechado; a pupila abre com o nível do microfone.
//   PENSANDO: o anel vira um arco que gira; pupila um pouco menor.
//   FALANDO:  a pupila (ou a boca, no modo pet) pulsa com o nível da fala.
enum class EyeActivity { NENHUMA, OUVINDO, PENSANDO, FALANDO };

// Que rosto aparece. A troca acontece com o olho fechado.
//   GLADOS:   um olho com anel.   PET: dois olhinhos e boca.
//   WHEATLEY: um olho entre duas placas de metal que se inclinam e abrem com a fala.
enum class EyeModo { GLADOS, PET, WHEATLEY };

// O que ela veste ou o que cai em volta, por cima de qualquer humor. Quem manda é o app,
// pela data. Os de chapéu abrem espaço: o rosto encolhe e desce.
enum class Enfeite { NENHUM, FESTA, NATAL, BRUXA, COELHO, PALHA, CORACOES, FOGOS };

class GladosEye {
 public:
  explicit GladosEye(Adafruit_SSD1306* display);
  bool begin();  // false se o OLED não responder no endereço configurado
  void draw();   // desenha agora (ignora o limite de quadros)
  // Chame a cada volta do loop(): anima molas, piscada automática e olhar
  // vago, e redesenha a ~30 quadros por segundo quando algo muda.
  void tick(unsigned long now);
  void blinkNow();  // não bloqueia
  /** Preso a algo perto: aponta para lá e o olhar não passeia pelos próximos `ms`. */
  void fitar(int x, int y, unsigned ms);
  void setLook(int x, int y);  // x: -10..10, y: -8..8 (alvo; o olho desliza até lá)
  void getLook(int& x, int& y) const;
  // Para onde a cabeça aponta. Só difere do olhar no modo Wheatley: o olho corre
  // para todo lado, e o pescoço acompanha uma vez em cada três (poupa os servos).
  void getCabeca(int& x, int& y) const { x = cabX_; y = cabY_; }
  void setExpression(EyeExpression e);  // morph suave + piscada curta de transição
  EyeExpression expression() const { return expression_; }
  // Atividade de fundo. Vale até a próxima chamada.
  void setActivity(EyeActivity a);
  // A que aparece agora: a fala ligada por setSpeaking() cobre a de fundo.
  EyeActivity activity() const { return speaking_ ? EyeActivity::FALANDO : activity_; }
  // Atalho para falas curtas: cobre a atividade de fundo com FALANDO e, no
  // false, devolve a que estava (falar no meio de PENSANDO volta a PENSANDO).
  void setSpeaking(bool speaking);
  bool isSpeaking() const { return activity() == EyeActivity::FALANDO; }
  // Nível do som, 0..1. Chame a cada volta do loop enquanto houver áudio.
  // "Sem áudio" não é "nível 0": sem chamadas por 300 ms, com valor negativo
  // ou NaN, ou sem nenhum som desde o começo da fala (ou há 1,5 s), FALANDO
  // usa o pulso sintético. Depois do primeiro som, 0 é uma pausa de verdade
  // e a pupila descansa.
  void setAudioLevel(float nivel);
  // Anel de foco: quanto falta, 1..0; negativo (ou NaN) desliga. Arco fino no
  // vão entre o anel e a íris; no modo pet, uma linha na base da tela. Os
  // arcos de OUVINDO e PENSANDO têm prioridade.
  void setProgresso(float fracao);
  void setModo(EyeModo m);
  void setPetMode(bool pet);  // dois olhinhos; a troca é mascarada por uma piscada
  bool wheatley() const { return wheatley_; }
  bool petMode() const { return petMode_; }

  // Ícones no lugar do olho (agenda, troféu, PR...). Veja data/icons.txt.
  // `nome` aceita apelidos (ex.: "pr", "conquista"). `texto` opcional aparece
  // ao lado. ms=0 usa a duração do ícone. Se já houver um ícone na tela,
  // entra numa fila de até 4. false se o nome não existir ou a fila encheu.
  bool showIcon(const char* nome, const char* texto = nullptr, unsigned ms = 0);
  bool iconActive() const { return icon_ >= 0 || pendingIcon_ >= 0; }
  // Pensa no que ouviu: olha para um canto alto e estreita o olho por `ms`. 0 desfaz.
  void refletir(unsigned ms);
  // Alguém falou: olha para a frente e fica atenta por `ms`.
  void atender(unsigned ms);
  void bocejar();  // fecha devagar, segura e reabre pesado
  // Dormindo, um balão com um ícone e uma palavra. false se ela está acordada.
  bool sonhar(const char* nome, const char* texto, unsigned ms = 9000);
  void clearIcons();  // limpa fila e devolve o olho
  // Notas musicais subindo dos dois lados do rosto por `ms`. Chamar de novo prolonga; 0 tira.
  void notas(unsigned ms);
  // Balde de pipoca no canto, estourando, enquanto ele assiste. Mesma regra do tempo.
  void pipoca(unsigned ms);
  // Enfeite por `ms`; chamar de novo prolonga, NENHUM tira. O chapéu fica parado, e o que
  // se mexe (confete, neve, corações, fogos) aparece em rajadas: cada quadro ocupa o I2C.
  void enfeitar(Enfeite e, unsigned ms);
  static bool enfeitePorNome(const char* nome, Enfeite& e);
  // Um jogo usa a tela: o rosto segue vivo, mas não desenha até ela ser devolvida.
  void emprestar(bool sim) { emprestada_ = sim; if (!sim) sujo_ = true; }

 private:
  // BRL, e não BR: o SDK do ESP32-S3 define a macro BR (registrador Xtensa).
  enum { LT, LB, AN, BRL, PU, GL, RS, LX, LY, TR, BO, RO, NPARAM };
  // Forma da pupila. Só troca com o olho fechado, como o modo pet.
  enum Forma { CIRCULO, CORACAO, ESPIRAL, ESTRELA };
  struct Blink {
    bool active = false;
    unsigned long t0 = 0;
    float from = 0.0f;  // de onde a pálpebra parte (piscada interrompida)
    float peak = 1.0f;
    unsigned short close = 85, hold = 25, open = 150;
  };

  Adafruit_SSD1306* display_;
  float p_[NPARAM], v_[NPARAM], t_[NPARAM];
  int cabX_ = 0, cabY_ = 0;        // olhar que a cabeça segue
  float rola_ = 0;                 // Wheatley: inclinação das placas, -1..1
  int lookX_ = 0, lookY_ = 0;      // olhar pedido (alvo)
  float jitX_ = 0, jitY_ = 0;      // microssacadas
  float blink_ = 0;                // 0 aberto .. 1 fechado
  Blink bl_;
  bool speaking_ = false;                        // camada do setSpeaking()
  EyeActivity activity_ = EyeActivity::NENHUMA;  // camada de fundo
  float speakT_ = 0;                             // fase do pulso sintético (s)
  // Intensidades 0..1, com mola: ouvindo, pensando, falando, pulso pelo áudio.
  enum { OUV, PEN, FAL, AUD, NATIV };
  float a_[NATIV] = {0, 0, 0, 0}, av_[NATIV] = {0, 0, 0, 0};
  float giro_ = 0;                 // cabeça do arco, em voltas (0..1)
  float picoVoz_ = 0;                    // o mais alto do som atual: a boca abre em relação a ele
  float nivel_ = 0, nivelAlvo_ = 0;  // suavizado e pedido
  unsigned long nivelMs_ = 0, somMs_ = 0;  // última medida; último som audível
  bool nivelOk_ = false, som_ = false;
  EyeExpression expression_ = EyeExpression::NORMAL;
  bool petMode_ = false, wheatley_ = false;
  int pendingPet_ = -1;            // -1 nada; senão, o EyeModo a aplicar com o olho fechado
  Forma forma_ = CIRCULO;
  int pendingForma_ = -1;          // -1 nada; senão, a Forma a aplicar
  int lado_ = 1;                   // DESCONFIADA: para que lado ela espia
  int progresso_ = -1;             // anel de foco, em passos do arco; -1 desligado
  unsigned long lastMs_ = 0;
  unsigned long nextBlink_ = 0, nextWander_ = 0, nextJit_ = 0;
  bool doubleBlink_ = false;
  uint32_t lastSig_ = 0;
  bool sujo_ = true;               // força o próximo desenho
  bool reflete_ = false;           // pensando no que ouviu
  unsigned long refleteAte_ = 0;
  int sonho_ = -1;                 // ícone do sonho; -1 = nenhum
  char sonhoTexto_[12] = {0};
  unsigned long sonhoT0_ = 0;
  unsigned sonhoMs_ = 0;
  bool emprestada_ = false;
  bool notas_ = false, pipoca_ = false;
  unsigned long notasAte_ = 0, pipocaAte_ = 0;
  Enfeite enfeite_ = Enfeite::NENHUM;
  unsigned long enfeiteAte_ = 0;

  struct IconReq { int id; unsigned ms; char text[40]; };
  static const int kIconQ = 4;
  IconReq q_[kIconQ];
  int qn_ = 0;
  IconReq cur_;
  int icon_ = -1;                  // ícone visível (-1 = olho)
  int pendingIcon_ = -1;           // aguardando a piscada fechar o olho
  unsigned long iconT0_ = 0;
  bool startIcon(const IconReq& r, bool viaBlink);
  void nextIcon(unsigned long now);
  void renderIcon();

  void applyTargets();
  void startBlink(float peak, unsigned short close, unsigned short hold,
                  unsigned short open, unsigned long now);
  void step(float dt, unsigned long now);
  void comecarFala();
  float pulsoFala() const;         // px somados pela fala (pupila ou boca)
  int pupila() const;              // raio final, em px
  void arco(int& cabeca, int& passos, int& grossura) const;
  void renderArco(int cx, int cy, int r);
  int quadroExtra() const;         // animação contínua do rosto; -1 se não há
  int progressoVisivel() const;    // passos do anel de foco; 0 se não aparece
  void petPupila(int& qx, int& qy) const;  // desvio da pupila no olhinho
  void renderPupila(int x, int y, int r);
  void renderGota(int x, int y);
  void renderZs();
  void renderSonho();
  void renderNotas();
  void renderPipoca();
  Enfeite enfeiteAgora() const { return expression_ == EyeExpression::FESTEIRA ? Enfeite::FESTA : enfeite_; }
  bool chapeu() const { const Enfeite e = enfeiteAgora(); return e != Enfeite::NENHUM && e < Enfeite::CORACOES; }
  void abrirEspaco();              // o rosto encolhe e desce para caber o chapéu
  int quadroEnfeite() const;       // passo do que cai em volta; -1 se nada se mexe
  void renderEmVolta();            // atrás do rosto
  void renderChapeu(int cx, int base);
  void renderOculos(int cx, int cy, int meia);
  void renderBochecha(int cx, int y);
  int salto() const;               // RINDO: o rosto sacode
  void render();
  void petRosto(int& x, int& y, int& meiaL, int& meiaA) const;  // desvio do rosto e meio tamanho dos olhos
  void renderPet();
  void renderWheatley();
};
