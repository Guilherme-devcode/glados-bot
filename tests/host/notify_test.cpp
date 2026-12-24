// Teste no PC do POST /notify (firmware/src/notify_proto.h): leitor + verificador,
// com o vetor HMAC compartilhado com a ponte e o OpenSSL no lugar do mbedtls.
// Com argumento ("agora"), lê uma requisição do stdin e imprime o status: é
// assim que o t_notify.sh confere o tools/notificar.py contra o firmware.
#include "notify_proto.h"
#include <openssl/hmac.h>
#include <cstdio>
#include <cstdlib>

static int falhas = 0;
#define CHECA(cond) do { if (!(cond)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #cond); falhas++; } } while (0)
using namespace notify;

static void hmac(const uint8_t* chave, const std::string& texto, uint8_t out[32]) {
  unsigned int n = 0;
  HMAC(EVP_sha256(), chave, 32, (const unsigned char*)texto.data(), texto.size(), out, &n);
}

static uint8_t chave[32];
static const long long T0 = 1766580000LL;
static const std::string CORPO = "{\"icon\":\"foguete\",\"text\":\"deploy ok\"}";

static std::string nonceN(int i) { char b[32]; std::snprintf(b, sizeof b, "nonce-%016d", i); return b; }

static std::string assinar(const std::string& tipo, long long ts, const std::string& nonce, const std::string& corpo) {
  uint8_t m[32];
  hmac(chave, ponteproto::textoAssinado(1, tipo, ts, nonce, corpo), m);
  return ponteproto::paraHex(m, 32);
}
static std::string pedido(const std::string& metodo, long long ts, const std::string& nonce, const std::string& corpo,
                          const std::string& mac, const std::string& caminho = "/notify") {
  return metodo + " " + caminho + " HTTP/1.1\r\nHost: robo\r\nUser-Agent: " + std::string(300, 'u') +
         "\r\nX-Glados-Ts: " + std::to_string(ts) + "\r\nX-GLADOS-Nonce:" + nonce + "\r\nx-glados-hmac: " + mac +
         " \r\nContent-Length: " + std::to_string(corpo.size()) + "\r\n\r\n" + corpo;
}
static int status(const std::string& bruto, long long agora, Guarda& g, const uint8_t* k = chave) {
  Requisicao r;
  for (char c : bruto) if (r.alimentar(c)) break;
  return verificar(r, k, agora, g, hmac).status;
}
static int bom(long long ts, const std::string& nonce, long long agora, Guarda& g) {
  return status(pedido("POST", ts, nonce, CORPO, assinar("notify", ts, nonce, CORPO)), agora, g);
}

int main(int argc, char** argv) {
  for (int i = 0; i < 32; i++) chave[i] = (uint8_t)i;
  if (argc > 1) {
    long long agora = std::atoll(argv[1]);
    std::string s; int c;
    while ((c = std::getchar()) != EOF) s += (char)c;
    Guarda g; g.iniciar(agora - 100);
    std::printf("%d\n", status(s, agora, g));
    return 0;
  }

  // Vetor compartilhado com a ponte (ponte_test.cpp).
  uint8_t m[32];
  hmac(chave, ponteproto::textoAssinado(1, "tarefa", T0, "00112233445566778899aabb",
       "{\"id\":\"r1a2b3c4\",\"acao\":\"testes\",\"repo\":\"painel-jobs\"}"), m);
  CHECA(ponteproto::paraHex(m, 32) == "f75200af2ea174d0b69d18796acde541ad60d7e51727ee722756e8f29bdcb30e");

  Guarda g;
  g.iniciar(T0 - 100);
  CHECA(bom(T0, nonceN(0), T0, g) == 200);
  CHECA(bom(T0, nonceN(0), T0, g) == 409);                       // replay
  const std::string mac = assinar("notify", T0, nonceN(1), CORPO);
  CHECA(status(pedido("GET", T0, nonceN(1), CORPO, mac), T0, g) == 405);
  CHECA(status("GET /notify?token=x&icon=pr HTTP/1.1\r\nHost: robo\r\n\r\n", T0, g) == 405);
  CHECA(status(pedido("PUT", T0, nonceN(1), CORPO, mac), T0, g) == 405);
  CHECA(status(pedido("POST", T0, nonceN(1), CORPO, mac, "/outro"), T0, g) == 404);
  // assinatura
  std::string ruim = mac; ruim[0] = ruim[0] == 'a' ? 'b' : 'a';
  CHECA(status(pedido("POST", T0, nonceN(1), CORPO, ruim), T0, g) == 401);
  CHECA(status(pedido("POST", T0, nonceN(1), CORPO, ""), T0, g) == 401);
  CHECA(status(pedido("POST", T0, nonceN(1), "{\"icon\":\"caveira\"}", mac), T0, g) == 401);  // corpo trocado
  CHECA(status(pedido("POST", T0 + 1, nonceN(1), CORPO, mac), T0, g) == 401);                 // ts trocado
  CHECA(status(pedido("POST", T0, nonceN(2), CORPO, mac), T0, g) == 401);                     // nonce trocado
  CHECA(status(pedido("POST", T0, nonceN(1), CORPO, assinar("tarefa", T0, nonceN(1), CORPO)), T0, g) == 401);  // outro tipo
  uint8_t outra[32] = {9};
  CHECA(status(pedido("POST", T0, nonceN(1), CORPO, mac), T0, g, outra) == 401);
  CHECA(status(pedido("POST", T0, nonceN(1), CORPO, mac), T0, g, nullptr) == 503);            // sem chave
  // relógio
  CHECA(status(pedido("POST", T0, nonceN(1), CORPO, mac), 0, g) == 503);                      // não sincronizado
  CHECA(status(pedido("POST", T0, nonceN(1), CORPO, mac), T0 + 31, g) == 401);
  CHECA(status(pedido("POST", T0, nonceN(1), CORPO, mac), T0 - 31, g) == 401);
  CHECA(bom(T0, "curto", T0, g) == 400);
  CHECA(status(pedido("POST", T0, nonceN(1), CORPO, mac), T0, g) == 200);                     // nada acima o gastou

  // Enchente de nonces válidos: a tabela recusa, nunca esquece dentro da janela.
  {
    Guarda e; e.iniciar(T0 - 100);
    CHECA(bom(T0, nonceN(0), T0, e) == 200);
    int cheias = 0;
    for (int i = 1; i < 200; i++) { int s = bom(T0 + 5, nonceN(i), T0 + 5, e); if (s == 429) cheias++; else CHECA(s == 200); }
    CHECA(cheias == 200 - Guarda::VAGAS);
    CHECA(bom(T0, nonceN(0), T0 + 5, e) == 409);
    CHECA(bom(T0, nonceN(0), T0 + 30, e) == 409);                // último segundo da janela
    CHECA(bom(T0 + 36, nonceN(500), T0 + 36, e) == 200);         // venceram: há vaga de novo
    CHECA(bom(T0, nonceN(0), T0 + 10, e) == 503);                // relógio atrasado pelo NTP não ressuscita
  }
  // Fluxo contínuo de milhares de avisos: cada replay dentro da janela é recusado.
  {
    Guarda e; e.iniciar(T0 - 100);
    for (int i = 0; i < 5000; i++) {
      CHECA(bom(T0 + i, nonceN(i), T0 + i, e) == 200);
      for (int v : {1, 17, 30}) if (i >= v) CHECA(bom(T0 + i - v, nonceN(i - v), T0 + i, e) != 200);
    }
  }
  // Reinício: o que valia antes do boot não passa, mesmo com a tabela vazia.
  {
    Guarda e; e.iniciar(T0 + 2);
    CHECA(bom(T0, nonceN(0), T0 + 2, e) == 503);
    CHECA(bom(T0 + 30, nonceN(1), T0 + 2, e) == 503);
    CHECA(bom(T0 + 33, nonceN(2), T0 + 33, e) == 200);
  }

  // Leitor: limites e lixo.
  Guarda l; l.iniciar(T0 - 100);
  CHECA(bom(T0, nonceN(7), T0, l) == 200);
  CHECA(status(pedido("POST", T0, nonceN(8), std::string(513, 'x'), mac), T0, l) == 413);
  CHECA(status("POST /notify HTTP/1.1\r\nContent-Length: 99999999999999999999999\r\n\r\n", T0, l) == 413);
  CHECA(status("POST /notify HTTP/1.1\r\nContent-Length: -1\r\n\r\n", T0, l) == 400);
  CHECA(status("POST /notify HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n0\r\n\r\n", T0, l) == 411);
  CHECA(status("POST /notify HTTP/1.1\r\nX: " + std::string(5000, 'a'), T0, l) == 431);
  CHECA(status(std::string(5000, 'a'), T0, l) == 431);
  CHECA(status("\r\n\r\nlixo\r\n", T0, l) == 400);
  CHECA(status("POST /notify HTTP/1.1\r\nX-Glados-Nonce: " + std::string(65, 'n') + "\r\n\r\n", T0, l) == 400);
  CHECA(status("POST /notify HTTP/1.1\r\nContent-Length: 50\r\n\r\nmeio", T0, l) == 400);

  if (falhas) { std::printf("%d falha(s)\n", falhas); return 1; }
  std::printf("notify ok: GET, HMAC, relogio, replay (com despejo e reinicio) e limites\n");
  return 0;
}
