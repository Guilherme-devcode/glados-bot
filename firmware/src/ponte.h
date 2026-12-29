#pragma once
// ponte.h — cliente da ponte com o PC (repositório glados-assistant, pasta ponte/).
//
// O robô pede uma AÇÃO de uma lista fechada que a ponte manda no "ola.ok";
// a ponte roda o Claude Code no PC (claude -p, login da assinatura, sem API key)
// e devolve fala, emoção e ícone. Tudo assinado com HMAC-SHA256 nos dois sentidos.
//
// Segurança do lado do robô:
// - A chave (32 bytes) fica na NVS; entra uma vez por "ponte chave <hex>" no Serial.
// - Ações que alteram arquivos pedem confirmação: só o botão BOOT segurado aprova.
//   "ponte sim" no Serial é recusado, porque um programa no PC consegue escrever
//   na porta serial.
// - Mensagens da ponte com HMAC errado, nonce repetido ou relógio fora de 30 s
//   são descartadas.
//
// Rede: WebSocket na porta 8787, caminho /ws. Acha o PC por mDNS
// (_glados-ponte._tcp) ou pelo IP gravado com "ponte host <ip>".

#include <Arduino.h>
#include <vector>
#include "ponte_proto.h"

enum class PonteEventoTipo { CONECTADA, DESCONECTADA, ACEITA, PROGRESSO, CONFIRMAR, FIM, ERRO };

struct PonteEvento {
  PonteEventoTipo tipo = PonteEventoTipo::ERRO;
  String id;
  String texto;   // fala, resumo do plano ou código de erro
  String icone;
  String emocao;
  String acao;
  String repo;
  bool sucesso = false;
  bool noApp = false;  // confirmar: a resposta vem do aplicativo, não do BOOT
};

class Ponte {
 public:
  void begin();                   // depois do Wi-Fi (ou sem ele: só lê a NVS)
  void tick(unsigned long agora);

  bool configurada() const { return chaveOk_; }
  bool conectada() const { return conectada_; }
  bool pronta() const { return pronta_; }
  bool temAcao(const char* nome) const;

  /** Manda uma tarefa. Devolve o id, ou "" se a ponte não está pronta ou a ação não existe. */
  String pedir(const String& acao, const String& repo, const String& texto);

  bool aguardandoConfirmacao() const { return aguardando_; }
  /** SÓ o botão físico chama isto. */
  void aprovar();
  void recusar();
  void cancelar();

  /** Próximo evento para o main.cpp tratar (rosto, fala). */
  bool take(PonteEvento& ev);

  /** Trata "ponte ..." do Serial. Devolve true se tratou; `resposta` é o que dizer. */
  bool comandoSerial(const String& linha, String& resposta);

  /** O Wi-Fi subiu: o PC pode ter outro IP. Sem IP fixo, procura de novo. */
  void redeMudou();
  /** Resposta ou aviso para o app no PC (painel.cpp), assinado como o resto. */
  bool enviarPainel(const String& dadosJson);

  // usado pelo callback do WebSocket
  void aoConectar();
  void aoDesconectar();
  void aoReceber(const char* dados, size_t n);
  void aoReceberBinario(const uint8_t* dados, size_t n);

  // usado pela voz (voz_cliente.h): mesmo envelope assinado e a chave do pareamento,
  // que não sai desta classe
  bool enviarVoz(const char* tipo, const char* dadosJson);
  bool enviarBinario(const uint8_t* dados, size_t n);
  bool hmacBruto(const uint8_t* dados, size_t n, uint8_t saida[32]) const;

 private:
  bool chaveOk_ = false;
  uint8_t chave_[ponteproto::CHAVE_BYTES] = {0};
  String host_;
  uint16_t porta_ = 8787;
  bool hostFixo_ = false;
  bool iniciado_ = false;
  bool conectada_ = false;
  bool pronta_ = false;
  bool mdnsIniciado_ = false;
  unsigned long proximaBusca_ = 0;
  unsigned long semPonteDesde_ = 0;
  long long offsetRelogio_ = 0;  // segundos da ponte - millis()/1000
  bool offsetOk_ = false;

  std::vector<ponteproto::AcaoInfo> acoes_;
  ponteproto::GuardaNonce guarda_;

  bool aguardando_ = false;
  String idPendente_;
  unsigned long prazoConfirmacao_ = 0;

  static const int FILA = 8;
  PonteEvento fila_[FILA];
  int ini_ = 0, n_ = 0;

  void carregar();
  void descobrir(unsigned long agora);
  void iniciarWs();
  long long agoraS() const;
  bool enviar(const char* tipo, const String& dadosJson);
  void empurrar(const PonteEvento& ev);
  void hmacHex(const std::string& texto, char out[65]) const;
  String novoId() const;
};
