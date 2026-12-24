#pragma once
// http_tarefa.h — UMA tarefa FreeRTOS para todo HTTPS de saída. O loop() pede e
// colhe por filas de tamanho fixo; nenhum String cruza as tarefas.
#include <stdint.h>

enum class HttpTipo : uint8_t { CLIMA, PRS, EXECUCOES };
static const int HTTP_TIPOS = 3;

struct HttpResposta {
  HttpTipo tipo;
  bool ok;         // false: sem rede, sem relógio, TLS recusado, status != 200...
  float temp;      // CLIMA
  int codigo;      // CLIMA
  long pr;         // PRS: número do PR aberto mais novo, 0 = nenhum
  char exec[24];   // EXECUCOES: id da última execução
  bool sucesso;    // EXECUCOES
};

// Chame só da tarefa do loop().
void httpBegin();
bool httpPedir(HttpTipo tipo);       // false se já há um pedido igual andando
bool httpColher(HttpResposta& r);    // não bloqueia
