// Teste no PC do leitor de respostas HTTP (firmware/src/http_resposta.h).
#include "http_resposta.h"
#include <cstdio>
#include <string>

static int falhas = 0;
#define CHECA(cond) do { if (!(cond)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #cond); falhas++; } } while (0)

static httpres::Leitor l;
static void ler(const std::string& s) { l.limpar(); for (char c : s) l.alimentar(c); }

int main() {
  ler("HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nabcdeLIXO");
  CHECA(l.status() == 200 && l.completo() && std::string(l.corpo()) == "abcde");
  ler("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n4\r\nabcd\r\n3;x=1\r\nefg\r\n0\r\n\r\n");
  CHECA(l.completo() && std::string(l.corpo()) == "abcdefg");
  ler("HTTP/1.0 200 OK\r\nX: " + std::string(5000, 'a') + "\r\n\r\nsem tamanho");
  CHECA(!l.completo() && std::string(l.corpo()) == "sem tamanho");
  ler("HTTP/1.1 304 Not Modified\r\nContent-Length: 0\r\n\r\n");
  CHECA(l.status() == 304 && l.completo());
  ler("lixo\r\n\r\n");
  CHECA(l.status() == 0 && l.completo());
  ler("HTTP/1.1 200 OK\r\n\r\n" + std::string(50000, 'x'));
  CHECA(l.completo() && std::string(l.corpo()).size() == httpres::Leitor::CORPO_MAX);

  float t = 0; int c = 0;
  const char* ok = "{\"current_units\":{\"temperature_2m\":\"C\",\"weather_code\":\"wmo\"},"
                   "\"current\":{\"time\":\"2026-12-24T10:00\",\"temperature_2m\":-3.4,\"weather_code\":61}}";
  CHECA(httpres::clima(ok, t, c) && t < -3.39f && t > -3.41f && c == 61);
  CHECA(!httpres::clima("{\"error\":true}", t, c));
  CHECA(!httpres::clima("", t, c));

  long n = -1;
  CHECA(httpres::prMaisNovo("[]", n) && n == 0);
  CHECA(httpres::prMaisNovo("[{\"id\":9,\"number\":42,\"title\":\"\\\"number\\\":7\"}]", n) && n == 42);
  CHECA(!httpres::prMaisNovo("{\"message\":\"rate limit\"}", n));
  CHECA(!httpres::prMaisNovo("[{\"id\":9,\"cort", n));

  char id[24]; bool s = false;
  CHECA(httpres::ultimaExecucao("{\"total_count\":3,\"workflow_runs\":[{\"id\":20123456789,\"conclusion\":\"success\"}]}", id, sizeof id, s) && s && std::string(id) == "20123456789");
  CHECA(httpres::ultimaExecucao("{\"workflow_runs\":[{\"id\":5,\"conclusion\":\"failure\"}]}", id, sizeof id, s) && !s);
  CHECA(!httpres::ultimaExecucao("{\"workflow_runs\":[{\"id\":5,\"conclusion\":null}]}", id, sizeof id, s));
  CHECA(!httpres::ultimaExecucao("{\"total_count\":0,\"workflow_runs\":[]}", id, sizeof id, s));

  if (falhas) { std::printf("%d falha(s)\n", falhas); return 1; }
  std::printf("http ok: chunked, corte do corpo, clima, PR e execucao\n");
  return 0;
}
