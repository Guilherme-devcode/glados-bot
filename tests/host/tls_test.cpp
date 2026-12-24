// Teste no PC da validação de cadeia (firmware/src/tls_raizes.h) com o mbedtls
// 2.28 de verdade. O t_tls.sh gera as cadeias com o openssl na hora.
// uso: tls_test <pasta dos certificados> <bundle de teste> <bundle do firmware>
#include "tls_raizes.h"
#include <cstdio>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <string>
#include <vector>

static int falhas = 0;
#define CHECA(cond) do { if (!(cond)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #cond); falhas++; } } while (0)

static std::string pasta;
static std::vector<uint8_t> ler(const std::string& c) {
  std::ifstream f(c, std::ios::binary);
  if (!f) { std::printf("sem %s\n", c.c_str()); falhas++; }
  return {std::istreambuf_iterator<char>(f), {}};
}
static long long relogio;
static tls::Contexto ctx;

// Devolve as flags da verificação, como o mbedtls_ssl faz com VERIFY_REQUIRED.
static uint32_t verifica(std::initializer_list<const char*> cadeia, const char* host = "robo.teste") {
  mbedtls_x509_crt crt, vazia;
  mbedtls_x509_crt_init(&crt);
  mbedtls_x509_crt_init(&vazia);
  for (const char* n : cadeia) {
    auto d = ler(pasta + "/" + n + ".der");
    CHECA(mbedtls_x509_crt_parse_der(&crt, d.data(), d.size()) == 0);
  }
  uint32_t flags = 0;
  int r = mbedtls_x509_crt_verify(&crt, &vazia, nullptr, host, &flags, tls::verificar, &ctx);
  CHECA((r == 0) == (flags == 0));
  CHECA(ctx.semAncora);  // sempre pronto para a próxima
  mbedtls_x509_crt_free(&crt);
  return flags;
}

static bool temRaiz(const std::vector<uint8_t>& b, const std::string& cn) {
  size_t i = 2;
  for (int n = b[0] << 8 | b[1]; n > 0; n--) {
    size_t a = b[i] << 8 | b[i + 1], c = b[i + 2] << 8 | b[i + 3];
    std::string nome(b.begin() + i + 4, b.begin() + i + 4 + a);
    size_t t = 0;
    if (nome.size() >= cn.size() && nome.compare(nome.size() - cn.size(), cn.size(), cn) == 0)
      return tls::acharRaiz(b.data(), &b[i + 4], a, t) == &b[i + 4 + a] && t == c;
    i += 4 + a + c;
  }
  return false;
}

int main(int, char** argv) {
  pasta = argv[1];
  auto bundle = ler(argv[2]);
  relogio = (long long)time(nullptr);
  ctx.bundle = bundle.data();
  ctx.agora = [] { return relogio; };
  const uint32_t NT = MBEDTLS_X509_BADCERT_NOT_TRUSTED;

  CHECA(verifica({"folha", "inter"}) == 0);
  CHECA(verifica({"folha", "inter", "raiz"}) == 0);            // servidor manda a raiz junto
  CHECA(verifica({"folha", "inter", "raiz_cruzada"}) == 0);    // topo assinado por raiz antiga, fora do bundle
  CHECA(verifica({"folha", "inter"}, "outro.teste") == MBEDTLS_X509_BADCERT_CN_MISMATCH);
  CHECA(verifica({"folha"}) & NT);                             // falta o intermediário
  CHECA(verifica({"folha_estranha", "estranha"}) & NT);        // raiz desconhecida
  CHECA(verifica({"folha_impostora", "impostora"}) & NT);      // mesmo nome da raiz, outra chave
  CHECA(verifica({"folha_forjada", "inter"}) & NT);            // diz ser do intermediário real, assinatura de outro
  CHECA(verifica({"folha_forjada", "inter", "raiz_cruzada"}) & NT);
  CHECA(verifica({"folha_de_folha", "folha", "inter"}) != 0);  // folha não pode assinar

  relogio += 3650LL * 86400;
  CHECA(verifica({"folha", "inter"}) & MBEDTLS_X509_BADCERT_EXPIRED);
  relogio = 1000000000;
  CHECA(verifica({"folha", "inter"}) & MBEDTLS_X509_BADCERT_FUTURE);
  relogio = 0;
  CHECA(verifica({"folha", "inter"}) != 0);                    // sem relógio, recusa

  // Bundle do firmware: raízes que GitHub (Sectigo/DigiCert) e Open-Meteo (Let's Encrypt) usam.
  auto fw = ler(argv[3]);
  for (const char* cn : {"ISRG Root X1", "ISRG Root X2", "USERTrust ECC Certification Authority",
                         "USERTrust RSA Certification Authority", "Sectigo Public Server Authentication Root E46",
                         "Sectigo Public Server Authentication Root R46", "DigiCert Global Root G2", "DigiCert Global Root G3"})
    if (!temRaiz(fw, cn)) { std::printf("FALHOU: bundle sem %s\n", cn); falhas++; }

  if (falhas) { std::printf("%d falha(s)\n", falhas); return 1; }
  std::printf("tls ok: cadeia, raiz cruzada, forjas, validade e raizes do bundle\n");
  return 0;
}
