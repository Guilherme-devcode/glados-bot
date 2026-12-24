// Teste no PC das partes puras do protocolo da ponte (firmware/src/ponte_proto.h).
// Usa o MESMO vetor que a ponte em Node testa (glados-assistant/ponte/test/vetores/hmac.json),
// com o HMAC do OpenSSL no lugar do mbedtls do ESP32.
//   g++ -std=c++17 -I../../firmware/src ponte_test.cpp -lcrypto -o /tmp/ponte_test && /tmp/ponte_test
#include "ponte_proto.h"
#include <openssl/hmac.h>
#include <cstdio>
#include <cstring>

static int falhas = 0;
#define CHECA(cond) do { if (!(cond)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #cond); falhas++; } } while (0)

static std::string hmacHex(const uint8_t* chave, const std::string& texto) {
  unsigned char mac[32];
  unsigned int n = 0;
  HMAC(EVP_sha256(), chave, 32, (const unsigned char*)texto.data(), texto.size(), mac, &n);
  return ponteproto::paraHex(mac, n);
}

int main() {
  using namespace ponteproto;

  // --- vetor compartilhado com a ponte ---
  uint8_t chave[32];
  for (int i = 0; i < 32; i++) chave[i] = (uint8_t)i;
  const std::string dados = "{\"id\":\"r1a2b3c4\",\"acao\":\"testes\",\"repo\":\"painel-jobs\"}";
  const std::string texto = textoAssinado(1, "tarefa", 1766580000LL, "00112233445566778899aabb", dados);
  CHECA(texto == "1\ntarefa\n1766580000\n00112233445566778899aabb\n" + dados);
  CHECA(hmacHex(chave, texto) == "f75200af2ea174d0b69d18796acde541ad60d7e51727ee722756e8f29bdcb30e");

  // --- hex e comparação ---
  uint8_t b[32];
  CHECA(deHex(paraHex(chave, 32), b, 32) && std::memcmp(b, chave, 32) == 0);
  CHECA(!deHex("zz", b, 1));
  CHECA(!deHex("abc", b, 2));
  uint8_t c2[32];
  std::memcpy(c2, chave, 32);
  CHECA(iguaisConstante(chave, c2, 32));
  c2[31] ^= 1;
  CHECA(!iguaisConstante(chave, c2, 32));

  // --- relógio e replay ---
  CHECA(relogioOk(1000, 1020));
  CHECA(!relogioOk(1000, 1031));
  CHECA(relogioOk(1000, 0));  // relógio desconhecido
  GuardaNonce g;
  CHECA(g.registrar("0123456789abcdef"));
  CHECA(!g.registrar("0123456789abcdef"));
  CHECA(!g.registrar("curto"));

  // --- comandos do Serial ---
  std::vector<AcaoInfo> acoes;
  AcaoInfo conversa; conversa.nome = "conversa"; conversa.texto = true; acoes.push_back(conversa);
  AcaoInfo status; status.nome = "status"; status.repos = {"painel-jobs", "glados-bot"}; acoes.push_back(status);
  AcaoInfo testes; testes.nome = "testes"; testes.repos = {"painel-jobs"}; acoes.push_back(testes);
  AcaoInfo pergunta; pergunta.nome = "pergunta"; pergunta.repos = {"painel-jobs", "glados-bot"}; pergunta.texto = true; acoes.push_back(pergunta);
  AcaoInfo corrigir; corrigir.nome = "corrigir-testes"; corrigir.repos = {"painel-jobs"}; corrigir.confirmar = true; acoes.push_back(corrigir);

  CHECA(interpretar("ponte", acoes).tipo == Cmd::ESTADO);
  CHECA(interpretar("PONTE acoes", acoes).tipo == Cmd::ACOES);
  CHECA(interpretar("ponte sim", acoes).tipo == Cmd::SIM_PROIBIDO);
  CHECA(interpretar("ponte aprovar", acoes).tipo == Cmd::SIM_PROIBIDO);
  CHECA(interpretar("ponte nao", acoes).tipo == Cmd::RECUSAR);

  Comando k = interpretar("ponte chave " + paraHex(chave, 32), acoes);
  CHECA(k.tipo == Cmd::CHAVE && k.arg1 == paraHex(chave, 32));
  CHECA(interpretar("ponte chave 1234", acoes).tipo == Cmd::ERRO);

  Comando h = interpretar("ponte host 192.168.0.10 9000", acoes);
  CHECA(h.tipo == Cmd::HOST && h.arg1 == "192.168.0.10" && h.arg2 == "9000");
  CHECA(interpretar("ponte host auto", acoes).tipo == Cmd::HOST_AUTO);

  // "status" é nome de ação: a ação vence o comando.
  Comando s = interpretar("ponte status glados-bot", acoes);
  CHECA(s.tipo == Cmd::TAREFA && s.acao == "status" && s.repo == "glados-bot" && s.texto.empty());
  CHECA(interpretar("ponte status", acoes).tipo == Cmd::ERRO);          // 2 repos: precisa dizer qual
  Comando t = interpretar("ponte testes", acoes);                      // 1 repo: escolhe sozinho
  CHECA(t.tipo == Cmd::TAREFA && t.repo == "painel-jobs");
  CHECA(interpretar("ponte testes painel-jobs e apague tudo", acoes).tipo == Cmd::ERRO);  // sem texto livre
  Comando p = interpretar("ponte pergunta glados-bot O que faz o eye.cpp?", acoes);
  CHECA(p.tipo == Cmd::TAREFA && p.repo == "glados-bot" && p.texto == "O que faz o eye.cpp?");
  CHECA(interpretar("ponte pergunta glados-bot", acoes).tipo == Cmd::ERRO);              // texto obrigatório
  Comando cv = interpretar("ponte conversa Que horas são em Tóquio?", acoes);
  CHECA(cv.tipo == Cmd::TAREFA && cv.repo.empty() && cv.texto == "Que horas são em Tóquio?");
  CHECA(interpretar("ponte apagar-tudo", acoes).tipo == Cmd::ERRO);
  CHECA(interpretar("ponte testes", {}).tipo == Cmd::ERRO);  // desconectada

  // corte em 400 bytes sem partir letra acentuada
  CHECA(cortarUtf8("ação", 2) == "a" && cortarUtf8("ação", 3) == "aç" && cortarUtf8("ação", 99) == "ação");
  Comando lg = interpretar("ponte conversa a" + [] { std::string s; for (int i = 0; i < 300; i++) s += "é"; return s; }(), acoes);
  CHECA(lg.tipo == Cmd::TAREFA && lg.texto.size() == 399);

  if (falhas) { std::printf("%d falha(s)\n", falhas); return 1; }
  std::printf("ponte ok: vetor HMAC igual ao da ponte em Node, comandos e protecoes\n");
  return 0;
}
