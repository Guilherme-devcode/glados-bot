#pragma once
// tls_raizes.h — valida a cadeia TLS contra o bundle de raízes (tools/gen_cert_bundle.py).
//
// O core 2.0.17 traz esp_crt_bundle.c, mas ele tem duas lacunas:
// 1) só confere o certificado do TOPO da cadeia enviada. Se o servidor manda um
//    certificado cruzado para uma raiz antiga que a Mozilla já tirou, falha,
//    mesmo com a raiz atual no meio da cadeia;
// 2) o mbedtls do SDK vem sem MBEDTLS_HAVE_TIME_DATE: validade nunca é conferida.
// Aqui a cadeia vale a partir do primeiro elo assinado por uma raiz do bundle,
// e desse elo para baixo todos têm que estar na validade.
//
// Só depende do mbedtls: tests/host/tls_test.cpp roda contra o mbedtls 2.28 do PC.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <ctime>
#include "mbedtls/md.h"
#include "mbedtls/pk.h"
#include "mbedtls/x509_crt.h"

namespace tls {

/** Chave pública (SPKI em DER) da raiz com esse nome, ou nullptr. */
inline const uint8_t* acharRaiz(const uint8_t* bundle, const uint8_t* nome, size_t tamNome, size_t& tamChave) {
  int n = bundle[0] << 8 | bundle[1];
  const uint8_t* p = bundle + 2;
  for (; n > 0; n--) {
    size_t a = (size_t)(p[0] << 8 | p[1]), c = (size_t)(p[2] << 8 | p[3]);
    if (a == tamNome && !std::memcmp(p + 4, nome, a)) { tamChave = c; return p + 4 + a; }
    p += 4 + a + c;
  }
  return nullptr;
}

inline bool assinadoPor(const mbedtls_x509_crt* filho, const uint8_t* chave, size_t tam) {
  mbedtls_pk_context pk;
  mbedtls_pk_init(&pk);
  uint8_t hash[MBEDTLS_MD_MAX_SIZE];
  const mbedtls_md_info_t* md = mbedtls_md_info_from_type(filho->sig_md);
  bool ok = md && mbedtls_pk_parse_public_key(&pk, chave, tam) == 0 &&
            mbedtls_pk_can_do(&pk, filho->sig_pk) &&
            mbedtls_md(md, filho->tbs.p, filho->tbs.len, hash) == 0 &&
            mbedtls_pk_verify_ext(filho->sig_pk, filho->sig_opts, &pk, filho->sig_md, hash,
                                  mbedtls_md_get_size(md), filho->sig.p, filho->sig.len) == 0;
  mbedtls_pk_free(&pk);
  return ok;
}

/** AAAAMMDDhhmmss como número, para comparar datas UTC. */
inline long long carimbo(int a, int m, int d, int h, int mi, int s) {
  return ((((a * 100LL + m) * 100 + d) * 100 + h) * 100 + mi) * 100 + s;
}
inline long long carimbo(const mbedtls_x509_time& t) { return carimbo(t.year, t.mon, t.day, t.hour, t.min, t.sec); }

struct Contexto {
  const uint8_t* bundle = nullptr;
  long long (*agora)() = nullptr;  // epoch UTC em segundos; 0 = não sabe (recusa)
  bool semAncora = true;           // ainda não achou elo assinado por uma raiz do bundle
};

/**
 * Callback de mbedtls_ssl_conf_verify. O mbedtls chama do topo (depth maior) até
 * o certificado do servidor (depth 0). NOT_TRUSTED chega no topo (a lista de CAs
 * dele é vazia) e TAMBÉM em qualquer elo com assinatura ruim: por isso a marca só
 * sai do certificado cuja assinatura por uma raiz do bundle foi conferida aqui.
 */
inline int verificar(void* p, mbedtls_x509_crt* crt, int depth, uint32_t* flags) {
  Contexto& c = *(Contexto*)p;
  if (c.semAncora) {
    size_t tam = 0;
    const uint8_t* chave = acharRaiz(c.bundle, crt->issuer_raw.p, crt->issuer_raw.len, tam);
    if (chave && assinadoPor(crt, chave, tam)) {
      c.semAncora = false;
      *flags &= ~(uint32_t)MBEDTLS_X509_BADCERT_NOT_TRUSTED;
    }
  }
  if (c.semAncora) {
    // Acima da âncora nada importa; se chegou ao servidor sem âncora, recusa.
    if (depth > 0) *flags = 0;
    else *flags |= MBEDTLS_X509_BADCERT_NOT_TRUSTED;
  } else {
    time_t t = (time_t)c.agora();
    struct tm g;
    gmtime_r(&t, &g);
    long long hoje = t > 0 ? carimbo(g.tm_year + 1900, g.tm_mon + 1, g.tm_mday, g.tm_hour, g.tm_min, g.tm_sec) : 0;
    if (hoje < carimbo(crt->valid_from)) *flags |= MBEDTLS_X509_BADCERT_FUTURE;
    if (hoje > carimbo(crt->valid_to)) *flags |= MBEDTLS_X509_BADCERT_EXPIRED;
  }
  if (depth == 0) c.semAncora = true;  // pronto para a próxima conexão
  return 0;
}

}  // namespace tls
