// fala.cpp — falar() sem travar: texto no Serial na hora certa, olho falando enquanto
// dura o áudio da ponte ou, sem áudio, um tempo proporcional ao texto (ver fala_fila.h).
#include "app.h"
#include "fala.h"
#include "painel.h"
#include "voz_cliente.h"

static fala::Fila<String, 6> fila;
static bool olhoFalando = false;

void gimbalTick(unsigned long agora) {
  static unsigned long proximo = 0;
  if (agora >= proximo) { gimbal.tick(); proximo = agora + 20; }
}

void falaTick(unsigned long agora) {
  bool audio = vozFalando();
  String texto;
  bool cortar = false;
  if (fila.tick(agora, audio, texto, cortar)) {
    if (cortar) { vozPararFala(); audio = false; }
    Serial.println(texto);
    painelFala(texto);
    eye.setExpression(emotions.eyeExpression());
  }
  // O áudio pode chegar sem texto (ou depois dele): o olho fala do mesmo jeito.
  bool falando = fila.ativa() || audio;
  if (falando != olhoFalando) { olhoFalando = falando; eye.setSpeaking(falando); }
}

bool falaAtiva() { return olhoFalando; }

void falarCom(const String& texto, fala::Prioridade p) {
  if (texto.length() == 0) return;
  String fora;
  // Fila cheia: a fala perde a vez no rosto, mas o texto dela sai no Serial.
  if (!fila.entrar(texto, p, fora)) Serial.println(String("(sem tempo de falar) ") + fora);
  falaTick(millis());  // calada, começa já: a resposta sai logo depois do comando
}

void falar(const String& texto) { falarCom(texto, fala::Prioridade::NORMAL); }

// Frase solta: 2 em 3 vezes combina com o humor atual, senão uma genérica.
void falarAleatoria() {
  if (gladosTomWheatley() || random(3) < 2) falar(gladosLinhaPorEmocao(emotions.name()));
  else falar(GLADOS_DIZ(G_LINHAS));
}
