// Teste no PC da lógica pura da voz (frente B). O HMAC é o do OpenSSL no lugar do mbedtls.
// Uso: voz_test <voz.json> <wav temporário> [gravação.wav]
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <openssl/hmac.h>
#include <string>
#include <thread>
#include <vector>
#include "audio_buffer.h"
#include "audio_pinos.h"
#include "fala_fila.h"
#include "toque.h"
#include "vad.h"
#include "voz_sessao.h"

static int falhas = 0;
#define CHECA(cond) do { if (!(cond)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #cond); falhas++; } } while (0)

static uint8_t chave[32];
static bool hmacTeste(const uint8_t* d, size_t n, uint8_t s[32]) {
  unsigned int k = 0;
  return HMAC(EVP_sha256(), chave, 32, d, n, s, &k) != nullptr;
}
typedef std::vector<int16_t> Pcm;
typedef std::vector<uint8_t> Bytes;

// ---------- buffer circular ----------
static void testeBuffer() {
  static audiobuf::BufferCircular<8> b;
  int16_t a[8] = {1, 2, 3, 4, 5, 6, 7, 8}, s[8];
  CHECA(b.escrever(a, 6) == 6 && b.usado() == 6 && b.espaco() == 2);
  CHECA(b.escrever(a, 6) == 2 && b.espaco() == 0);  // cheio: só entra o que cabe
  CHECA(b.ler(s, 7) == 7 && s[0] == 1 && s[5] == 6 && s[6] == 1);
  CHECA(b.escrever(a, 5) == 5);                     // dá a volta
  CHECA(b.ler(s, 8) == 6 && s[0] == 2 && s[1] == 1 && s[5] == 5);
  b.escrever(a, 4);
  b.descartar();
  b.escrever(a + 4, 2);                             // o que vem depois do descarte sobrevive
  CHECA(b.ler(s, 8) == 2 && s[0] == 5 && s[1] == 6);
  b.escrever(a, 3);
  b.limpar();
  CHECA(b.usado() == 0 && b.ler(s, 8) == 0);

  // Duas tarefas de verdade: nada se perde nem troca de ordem.
  static audiobuf::BufferCircular<256> c;
  const int total = 200000;
  std::thread produtor([&] {
    for (int i = 0; i < total;) { int16_t v = (int16_t)i; if (c.escrever(&v, 1)) i++; else std::this_thread::yield(); }
  });
  bool ordem = true;
  for (int i = 0; i < total;) {
    int16_t v[32];
    size_t n = c.ler(v, 32);
    if (!n) std::this_thread::yield();
    for (size_t k = 0; k < n; k++, i++) ordem = ordem && v[k] == (int16_t)i;
  }
  produtor.join();
  CHECA(ordem);

  Pcm dc(320, 1000);
  CHECA(audiobuf::rms(dc.data(), dc.size()) < 1);   // só deslocamento contínuo = silêncio
  CHECA(audiobuf::nivelDeRms(0) == 0 && audiobuf::nivelDeRms(32768) == 1);
  CHECA(audiobuf::nivelDeRms(300) > 0.1f && audiobuf::nivelDeRms(300) < audiobuf::nivelDeRms(3000));
  CHECA(audiobuf::de32(INT32_MAX, 13) == 32767 && audiobuf::de32(INT32_MIN, 13) == -32768);
  CHECA(audiobuf::de32(5 << 16, 16) == 5 && audiobuf::de32(-(5 << 16), 16) == -5);
}

static void testePinos() {
  int outros[] = {8, 9, 5, 6, 0, -1};
  int compacta[] = {5, 4, 6, 15, 16, 7};  // bate nos servos de `outros`
  int kit[] = {13, 14, 11, 12, 0, 41, 42, 40, 39, 48}, psram[] = {4, 5, 35};
  int livre[] = {2, 1, 42, 40, 41, 39};
  int repetido[] = {2, 1, 2}, flash[] = {2, 1, 30}, usb[] = {19, 1, 2};
  CHECA(audiopinos::conflito(compacta, 6, outros, 6) == 5);
  CHECA(audiopinos::conflito(livre, 6, outros, 6) == -1);
  CHECA(audiopinos::conflito(repetido, 3, outros, 6) == 2);
  CHECA(audiopinos::conflito(flash, 3, outros, 6) == 30);
  CHECA(audiopinos::conflito(compacta, 6, kit, 10) == -1);  // pinos do robô LAFVIN (config.h)
  CHECA(audiopinos::conflito(psram, 3, kit, 10) == 35);
  CHECA(audiopinos::conflito(usb, 3, outros, 6) == 19);
}

// ---------- WAVs sintéticos ----------
static uint32_t semente = 1;
static float ruido() { semente = semente * 1664525u + 1013904223u; return (float)(int32_t)semente / 2147483648.0f; }

static void silencio(Pcm& p, float s, float amp) {
  for (int i = 0; i < (int)(s * vad::TAXA); i++) p.push_back((int16_t)(amp * ruido()));
}
static void tom(Pcm& p, float s, float hz, float amp) {
  for (int i = 0; i < (int)(s * vad::TAXA); i++) p.push_back((int16_t)(amp * sinf(6.2831853f * hz * i / vad::TAXA) + 20 * ruido()));
}
// Fala simulada: sílabas de 180 ms (harmônicos de 130 Hz com envelope) e pausas de 70 ms.
static void voz(Pcm& p, float s, float amp, float fundo = 25) {
  int ciclo = vad::TAXA / 4, som = vad::TAXA * 18 / 100;
  for (int i = 0; i < (int)(s * vad::TAXA); i++) {
    int k = i % ciclo;
    float env = k < som ? sinf(3.1415927f * k / som) : 0, v = 0;
    for (int h = 1; h <= 8; h++) v += sinf(6.2831853f * 130 * h * i / vad::TAXA) / h;
    p.push_back((int16_t)(amp * env * v * 0.5f + fundo * ruido()));
  }
}

static void gravarWav(const char* nome, const Pcm& p) {
  std::ofstream f(nome, std::ios::binary);
  uint32_t dados = (uint32_t)p.size() * 2;
  auto u32 = [&](uint32_t v) { f.write((char*)&v, 4); };
  auto u16 = [&](uint16_t v) { f.write((char*)&v, 2); };
  f << "RIFF"; u32(36 + dados); f << "WAVEfmt "; u32(16); u16(1); u16(1);
  u32(vad::TAXA); u32(vad::TAXA * 2); u16(2); u16(16); f << "data"; u32(dados);
  f.write((const char*)p.data(), dados);
}
static bool lerWav(const char* nome, Pcm& p) {
  std::ifstream f(nome, std::ios::binary);
  std::string b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  if (b.size() < 44 || b.compare(0, 4, "RIFF") || b.compare(8, 4, "WAVE")) return false;
  bool formato = false;
  for (size_t i = 12; i + 8 <= b.size();) {
    uint32_t n;
    memcpy(&n, &b[i + 4], 4);
    if (!b.compare(i, 4, "fmt ") && i + 24 <= b.size()) {
      uint16_t pcm, canais, bits; uint32_t taxa;
      memcpy(&pcm, &b[i + 8], 2); memcpy(&canais, &b[i + 10], 2); memcpy(&taxa, &b[i + 12], 4); memcpy(&bits, &b[i + 22], 2);
      formato = pcm == 1 && canais == 1 && taxa == (uint32_t)vad::TAXA && bits == 16;
    } else if (!b.compare(i, 4, "data")) {
      size_t m = b.size() - i - 8;
      if (n < m) m = n;
      p.resize(m / 2);
      memcpy(p.data(), &b[i + 8], p.size() * 2);
      return formato;
    }
    i += 8 + n + (n & 1);
  }
  return false;
}

struct Trecho { float inicio, fim; vad::Ev como; };
static std::vector<Trecho> rodarVad(const Pcm& p, vad::Vad& v) {
  std::vector<Trecho> r;
  for (size_t i = 0; i + vad::AMOSTRAS <= p.size(); i += vad::AMOSTRAS) {
    vad::Ev e = v.quadro(&p[i]);
    float t = (float)i / vad::TAXA;
    if (e == vad::Ev::INICIO) r.push_back({t, -1, e});
    else if (e != vad::Ev::NADA) { r.back().fim = t; r.back().como = e; }
  }
  return r;
}
// Passa pelo arquivo de propósito: o teste usa o mesmo caminho de uma gravação real.
static std::vector<Trecho> peloWav(const char* tmp, const Pcm& p) {
  Pcm q;
  gravarWav(tmp, p);
  CHECA(lerWav(tmp, q) && q == p);
  vad::Vad v;
  return rodarVad(q, v);
}

static void testeVad(const char* tmp) {
  { Pcm p; silencio(p, 10, 0); CHECA(peloWav(tmp, p).empty()); }
  { Pcm p; silencio(p, 10, 60); CHECA(peloWav(tmp, p).empty()); }      // chiado de sala
  { Pcm p; silencio(p, 2, 40); voz(p, 2.5f, 6000); silencio(p, 2, 40);
    auto r = peloWav(tmp, p);
    CHECA(r.size() == 1);
    if (r.size() == 1) {
      CHECA(r[0].inicio >= 2 && r[0].inicio < 2.2f);
      CHECA(r[0].como == vad::Ev::FIM && r[0].fim > 4.8f && r[0].fim < 5.6f);
    } }
  { Pcm p; silencio(p, 1, 40); voz(p, 1, 3000); silencio(p, 0.4f, 40); voz(p, 1, 3000); silencio(p, 2, 40);
    CHECA(peloWav(tmp, p).size() == 1); }                              // vírgula de 400 ms não corta
  { Pcm p; silencio(p, 1, 40); voz(p, 1, 3000); silencio(p, 1.5f, 40); voz(p, 1, 3000); silencio(p, 2, 40);
    CHECA(peloWav(tmp, p).size() == 2); }
  { Pcm p; silencio(p, 1, 40); tom(p, 0.02f, 1000, 15000); silencio(p, 1, 40); CHECA(peloWav(tmp, p).empty()); }  // estalo
  { Pcm p; silencio(p, 1, 40); tom(p, 8, 440, 3000); silencio(p, 1, 40);
    auto r = peloWav(tmp, p);                                          // apito: vira piso e para sozinho
    CHECA(r.size() == 1 && r[0].como == vad::Ev::FIM && r[0].fim < 5); }
  { Pcm p; silencio(p, 6, 700); voz(p, 2, 9000, 700); silencio(p, 2, 700);  // ventilador + fala alta
    auto r = peloWav(tmp, p);
    CHECA(!r.empty() && r.back().inicio >= 6 && r.back().inicio < 6.3f && r.back().fim > 8); }
  { Pcm p; silencio(p, 1, 40); voz(p, 20, 6000); auto r = peloWav(tmp, p);
    CHECA(!r.empty() && r[0].como == vad::Ev::FIM_MAX && r[0].fim - r[0].inicio > 14.9f && r[0].fim - r[0].inicio < 15.1f); }
}

// ---------- quadros ----------
static std::string campo(const std::string& j, const char* nome) {
  size_t i = j.find(std::string("\"") + nome + "\"");
  if (i == std::string::npos) return "";
  i = j.find_first_not_of(" :\"", i + strlen(nome) + 2);
  return j.substr(i, j.find_first_of("\",\n}", i) - i);
}
static Bytes hex(const std::string& h) { Bytes b(h.size() / 2); CHECA(ponteproto::deHex(h, b.data(), b.size())); return b; }

static Bytes montar(uint8_t tipo, uint32_t seq, const Bytes& pcm, const char* sessao) {
  Bytes q(vozproto::QUADRO_MAX);
  memcpy(&q[vozproto::CAB], pcm.data(), pcm.size());
  q.resize(vozproto::fechar(q.data(), tipo, seq, pcm.size(), sessao, hmacTeste));
  return q;
}

static void testeQuadros(const char* arquivo) {
  using namespace vozproto;
  std::ifstream f(arquivo);
  std::string j((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  Bytes k = hex(campo(j, "chave")), pcm = hex(campo(j, "pcm")), quadro = hex(campo(j, "quadro"));
  std::string s = campo(j, "sessao");
  CHECA(k.size() == 32 && s == "v0000001" && campo(j, "tipo") == "1" && campo(j, "seq") == "0");
  for (int i = 0; i < 32; i++) CHECA(k[i] == i);
  memcpy(chave, k.data(), 32);
  CHECA(montar(1, 0, pcm, s.c_str()) == quadro && quadro.size() == 5 + 8 + 32);

  uint8_t r[RASCUNHO];
  CHECA(conferir(quadro.data(), quadro.size(), 1, 0, s.c_str(), hmacTeste, r) == Erro::OK);
  CHECA(conferir(quadro.data(), quadro.size(), 1, 0, "v0000002", hmacTeste, r) == Erro::ASSINATURA);
  CHECA(conferir(quadro.data(), quadro.size(), 2, 0, s.c_str(), hmacTeste, r) == Erro::TIPO);
  CHECA(conferir(quadro.data(), quadro.size(), 1, 1, s.c_str(), hmacTeste, r) == Erro::SEQ);
  CHECA(conferir(quadro.data(), quadro.size() - 1, 1, 0, s.c_str(), hmacTeste, r) == Erro::TAMANHO);
  CHECA(conferir(quadro.data(), 10, 1, 0, s.c_str(), hmacTeste, r) == Erro::TAMANHO);
  for (size_t i = 0; i < quadro.size(); i++) {  // qualquer bit trocado é pego
    Bytes q = quadro;
    q[i] ^= 1;
    CHECA(conferir(q.data(), q.size(), 1, 0, s.c_str(), hmacTeste, r) == Erro::ASSINATURA);
  }
  Bytes cheio(PCM_MAX, 7), q = montar(2, 0x01020304, cheio, "abcdefghij-12345");
  CHECA(q.size() == QUADRO_MAX && q[1] == 1 && q[2] == 2 && q[3] == 3 && q[4] == 4);
  CHECA(conferir(q.data(), q.size(), 2, 0x01020304, "abcdefghij-12345", hmacTeste, r) == Erro::OK);
  Bytes grande(QUADRO_MAX + 2);
  CHECA(conferir(grande.data(), grande.size(), 2, 0, "a", hmacTeste, r) == Erro::TAMANHO);
  uint8_t t[QUADRO_MAX];
  CHECA(fechar(t, 1, 0, 0, "a", hmacTeste) == 0 && fechar(t, 1, 0, 3, "a", hmacTeste) == 0);
  CHECA(fechar(t, 1, 0, PCM_MAX + 2, "a", hmacTeste) == 0 && fechar(t, 1, 0, 2, "A", hmacTeste) == 0);

  CHECA(sessaoValida("v0000001") && sessaoValida("a") && sessaoValida("abcdefghij-12345"));
  CHECA(!sessaoValida("") && !sessaoValida(nullptr) && !sessaoValida("abcdefghij-123456") && !sessaoValida("a b") && !sessaoValida("V1") && !sessaoValida("a\""));
  char nome[14];
  const uint8_t rr[6] = {0, 0xff, 0x1a, 2, 3, 4};
  nomeSessao(rr, nome);
  CHECA(!strcmp(nome, "v00ff1a020304") && sessaoValida(nome));
}

// ---------- servidor falso ----------
static struct Servidor {
  bool no_ar = true;
  int inicios = 0, fins = 0, quadros = 0, erros = 0, falharNoQuadro = -1;
  long prometidos = -1;
  std::string sessao, origem;
  Pcm pcm;
} srv;

static bool srvPronta() { return srv.no_ar; }
static bool srvJson(const char* tipo, const char* dados) {
  std::string d = dados;
  if (!strcmp(tipo, "voz.inicio")) {
    srv.inicios++; srv.quadros = 0; srv.pcm.clear();
    srv.sessao = campo(d, "sessao"); srv.origem = campo(d, "origem");
    if (campo(d, "taxa") != "16000") srv.erros++;
  } else if (!strcmp(tipo, "voz.fim")) {
    srv.fins++; srv.prometidos = atol(campo(d, "quadros").c_str());
    if (campo(d, "sessao") != srv.sessao) srv.erros++;
  } else srv.erros++;
  return true;
}
// Confere sem usar o vozproto: refaz o texto assinado byte a byte.
static bool srvBinario(const uint8_t* b, size_t n) {
  if (srv.quadros == srv.falharNoQuadro) return false;
  Bytes texto(b, b + n - 32);
  texto.insert(texto.end(), srv.sessao.begin(), srv.sessao.end());
  uint8_t mac[32];
  hmacTeste(texto.data(), texto.size(), mac);
  uint32_t seq = (uint32_t)b[1] << 24 | b[2] << 16 | b[3] << 8 | b[4];
  if (memcmp(mac, b + n - 32, 32) || b[0] != 1 || seq != (uint32_t)srv.quadros || n > 1317 || (n - 37) % 2) srv.erros++;
  for (size_t i = 5; i + 1 < n - 32; i += 2) srv.pcm.push_back((int16_t)(b[i] | b[i + 1] << 8));
  srv.quadros++;
  return true;
}
static VozTransporte transporte() {
  VozTransporte t;
  t.pronta = srvPronta; t.enviarJson = srvJson; t.enviarBinario = srvBinario; t.hmac = hmacTeste;
  return t;
}
static int nomes = 0;
static void novoNome(char s[14]) { uint8_t r[6] = {0, 0, 0, 0, 0, (uint8_t)++nomes}; vozproto::nomeSessao(r, s); }

static std::vector<vozsessao::Escuta::Ev> alimentar(vozsessao::Escuta& e, const VozTransporte& t, const Pcm& p) {
  std::vector<vozsessao::Escuta::Ev> r;
  for (size_t i = 0; i + vad::AMOSTRAS <= p.size(); i += vad::AMOSTRAS) {
    auto ev = e.quadro(t, &p[i], novoNome);
    if (ev != vozsessao::Escuta::Ev::NADA) r.push_back(ev);
  }
  return r;
}

static void testeSessaoMic() {
  using vozsessao::Escuta;
  VozTransporte t = transporte();
  static Escuta e;
  Pcm p;
  silencio(p, 1, 40);
  size_t comeco = p.size();
  voz(p, 2, 6000);
  silencio(p, 1, 40);

  srv = Servidor();
  CHECA(alimentar(e, t, p).empty() && srv.inicios == 0);  // sem gatilho não sai nada
  e.armar(false);
  auto ev = alimentar(e, t, p);
  CHECA(ev.size() == 2 && ev[0] == Escuta::Ev::COMECOU && ev[1] == Escuta::Ev::TERMINOU);
  CHECA(srv.inicios == 1 && srv.fins == 1 && srv.erros == 0 && srv.origem == "botao");
  CHECA(srv.quadros > 50 && srv.prometidos == srv.quadros && e.quadros() == (uint32_t)srv.quadros);
  CHECA(e.estado() == Escuta::Estado::PARADA);
  // Pré-roll: a primeira sílaba inteira foi, com um pouco de silêncio antes.
  Pcm silaba(p.begin() + comeco, p.begin() + comeco + 1600);
  auto onde = std::search(srv.pcm.begin(), srv.pcm.end(), silaba.begin(), silaba.end());
  CHECA(onde != srv.pcm.end() && onde - srv.pcm.begin() >= 1600);

  std::string primeira = srv.sessao;
  e.armar(false);
  alimentar(e, t, p);
  CHECA(srv.sessao != primeira && srv.erros == 0);  // nome novo a cada sessão

  srv = Servidor();                                 // ninguém falou: fecha sozinha
  Pcm quieto;
  silencio(quieto, 8, 40);
  e.armar(false);
  ev = alimentar(e, t, quieto);
  CHECA(ev.size() == 1 && ev[0] == Escuta::Ev::NADA_OUVIDO && srv.inicios == 0 && e.estado() == Escuta::Estado::PARADA);

  srv = Servidor();                                 // "terminei" pelo botão no meio
  Pcm meio(p.begin(), p.begin() + comeco + 16000);
  e.armar(false);
  alimentar(e, t, meio);
  CHECA(e.estado() == Escuta::Estado::ENVIANDO && e.terminarJa(t) == Escuta::Ev::TERMINOU);
  CHECA(srv.fins == 1 && srv.prometidos == srv.quadros && srv.erros == 0);

  srv = Servidor();                                 // rede cai já no pré-roll (15 quadros): não chega a começar
  srv.falharNoQuadro = 10;
  e.armar(false);
  ev = alimentar(e, t, p);
  CHECA(ev.size() == 1 && ev[0] == Escuta::Ev::FALHOU && srv.fins == 0 && e.estado() == Escuta::Estado::PARADA);

  srv = Servidor();                                 // rede cai no meio da fala
  srv.falharNoQuadro = 30;
  e.armar(false);
  ev = alimentar(e, t, p);
  CHECA(ev.size() == 2 && ev[1] == Escuta::Ev::FALHOU && srv.fins == 0 && e.estado() == Escuta::Estado::PARADA);

  srv = Servidor();                                 // escuta contínua: uma sessão por fala
  Pcm duas = p;
  duas.insert(duas.end(), p.begin(), p.end());
  e.armar(true);
  alimentar(e, t, duas);
  CHECA(srv.inicios == 2 && srv.fins == 2 && srv.erros == 0 && srv.origem == "wake" && e.estado() == Escuta::Estado::ESPERANDO);

  srv = Servidor();                                 // sem transporte ligado não abre sessão
  vozsessao::SessaoMic m;
  CHECA(!VozTransporte().ok() && !m.iniciar(VozTransporte(), "a", "botao"));
  srv.no_ar = false;
  CHECA(!m.iniciar(t, "a", "botao"));
  srv.no_ar = true;                                 // último quadro parcial também vai
  int16_t resto[700] = {0};
  CHECA(m.iniciar(t, "a", "botao") && m.enviar(t, resto, 700) && m.terminar(t) && srv.quadros == 2 && srv.pcm.size() == 700 && srv.erros == 0);
  CHECA(!m.terminar(t));
}

static void testeRecepcao() {
  using vozproto::Erro;
  vozsessao::RecepcaoFala r;
  int16_t pcm[vozproto::AMOSTRAS_QUADRO];
  size_t n = 0;
  Bytes som = {1, 0, 0xfe, 0xff};
  auto ver = [&](const Bytes& q) { return r.quadro(q.data(), q.size(), hmacTeste, pcm, n, 0); };

  CHECA(ver(montar(2, 0, som, "f1")) == Erro::SEM_SESSAO);
  CHECA(!r.iniciar("f1", 24000, 0) && !r.iniciar("F1", 16000, 0));
  CHECA(r.iniciar("f1", 16000, 0));
  CHECA(ver(montar(2, 0, som, "f1")) == Erro::OK && n == 2 && pcm[0] == 1 && pcm[1] == -2);
  CHECA(ver(montar(2, 1, som, "f1")) == Erro::OK && r.quadros() == 2);
  CHECA(!r.terminar("outra") && r.aberta() && r.terminar("f1") && !r.aberta());

  struct { Bytes q; Erro e; } ruins[] = {
      {montar(2, 0, som, "f2"), Erro::SEQ},         // repetido
      {montar(2, 2, som, "f2"), Erro::SEQ},         // pulou um
      {montar(1, 1, som, "f2"), Erro::TIPO},        // quadro de mic devolvido ao robô
      {montar(2, 1, som, "f1"), Erro::ASSINATURA},  // de outra sessão
  };
  for (auto& x : ruins) {
    r.iniciar("f2", 16000, 0);
    CHECA(ver(montar(2, 0, som, "f2")) == Erro::OK);
    CHECA(ver(x.q) == x.e && n == 0 && !r.aberta());
    CHECA(ver(montar(2, 1, som, "f2")) == Erro::SEM_SESSAO);  // o resto da sessão não passa
  }
  r.iniciar("f3", 16000, 1000);
  CHECA(!r.expirou(990) && !r.expirou(8999) && r.expirou(9000) && !r.aberta() && !r.expirou(99999));
}

// ---------- duplo toque ----------
struct Passo { int ms; bool apertado; bool plano; };
static std::string tocar(std::vector<Passo> passos) {
  toque::Detector d;
  std::string r;
  unsigned long t = 5000;
  passos.push_back({1000, false, passos.back().plano});
  for (auto& p : passos)
    for (int i = 0; i < p.ms; i += 5, t += 5) {
      auto e = d.tick(p.apertado, t, p.plano);
      if (e != toque::Ev::NADA) r += e == toque::Ev::SIMPLES ? 'S' : e == toque::Ev::DUPLO ? 'D' : 'L';
    }
  return r;
}
static void testeToque() {
  const bool A = true, s = false, P = true, n = false;
  CHECA(tocar({{100, A, n}}) == "S");
  CHECA(tocar({{100, A, n}, {150, s, n}, {100, A, n}}) == "D");
  CHECA(tocar({{100, A, n}, {600, s, n}, {100, A, n}}) == "SS");  // devagar: dois simples
  CHECA(tocar({{2200, A, n}}) == "L");
  CHECA(tocar({{6000, A, n}}) == "L");                            // só uma vez por aperto
  CHECA(tocar({{1000, A, n}}) == "");                             // nem curto nem longo, como antes
  CHECA(tocar({{100, A, n}, {150, s, n}, {2200, A, n}}) == "L");
  CHECA(tocar({{10, A, n}, {10, s, n}, {10, A, n}, {10, s, n}}) == "");                      // repique
  CHECA(tocar({{10, A, n}, {10, s, n}, {100, A, n}, {10, s, n}, {10, A, n}}) == "S");
  CHECA(tocar({{100, A, n}, {100, s, n}, {100, A, n}, {100, s, n}, {100, A, n}, {100, s, n}, {100, A, n}}) == "DD");
  // Com plano esperando: só segurar 2 s vale.
  CHECA(tocar({{50, s, P}, {100, A, P}}) == "");
  CHECA(tocar({{50, s, P}, {100, A, P}, {150, s, P}, {100, A, P}}) == "");
  CHECA(tocar({{50, s, P}, {900, A, P}, {50, s, P}, {900, A, P}, {50, s, P}, {900, A, P}}) == "");  // tempo não soma
  CHECA(tocar({{50, s, P}, {2200, A, P}}) == "L");
  // Plano chega com o dedo já no botão: esse aperto não aprova; o próximo, sim.
  CHECA(tocar({{1900, A, n}, {3000, A, P}}) == "");
  CHECA(tocar({{1900, A, n}, {500, A, P}, {200, s, P}, {2200, A, P}}) == "L");
  CHECA(tocar({{50, s, P}, {1900, A, P}, {3000, A, n}}) == "");   // venceu no meio: não vira troca de modo
  CHECA(tocar({{100, A, n}, {100, s, P}, {100, A, P}}) == "");    // plano entre os dois toques
}

// ---------- fila de fala ----------
static void testeFala() {
  using fala::Prioridade;
  typedef fala::Fila<std::string, 3> F;
  std::string t, fora;
  bool corta = false;
  const std::string longa(100, 'x');  // 6 s
  CHECA(fala::duracao(std::string("oi")) == 1200 && fala::duracao(longa) == 6000);
  CHECA(fala::duracao(std::string(1000, 'x')) == 12000);
  std::string acento;
  for (int i = 0; i < 50; i++) acento += "ã";
  CHECA(fala::duracao(acento) == 3000);

  { F f;                                                        // duas seguidas não se atropelam
    f.entrar(longa, Prioridade::NORMAL, fora);
    CHECA(f.tick(100, false, t, corta) && t == longa && f.ativa());
    f.entrar("dois", Prioridade::NORMAL, fora);
    CHECA(!f.tick(90, false, t, corta));                        // relógio do loop um pouco atrás
    CHECA(!f.tick(1299, false, t, corta));
    CHECA(f.tick(1300, false, t, corta) && t == "dois" && !corta);
    CHECA(!f.tick(2499, false, t, corta) && f.ativa());
    CHECA(!f.tick(2500, false, t, corta) && !f.ativa()); }
  { F f; f.entrar(longa, Prioridade::NORMAL, fora);             // sozinha dura o texto todo
    f.tick(0, false, t, corta);
    f.tick(5999, false, t, corta); CHECA(f.ativa());
    f.tick(6000, false, t, corta); CHECA(!f.ativa()); }
  { F f; f.entrar("oi", Prioridade::NORMAL, fora);              // o áudio manda na duração
    f.tick(0, true, t, corta);
    f.entrar("depois", Prioridade::NORMAL, fora);
    CHECA(!f.tick(20000, true, t, corta) && f.ativa());
    CHECA(f.tick(20001, false, t, corta) && t == "depois"); }
  { F f; f.entrar(longa, Prioridade::NORMAL, fora);             // áudio curto encerra o texto longo
    f.tick(0, false, t, corta); f.tick(100, true, t, corta);
    f.tick(2000, false, t, corta); CHECA(!f.ativa()); }
  { F f; f.entrar("comum", Prioridade::NORMAL, fora);           // plano corta fala comum com áudio
    f.tick(0, true, t, corta);
    f.entrar("comum 2", Prioridade::NORMAL, fora);
    f.entrar("plano", Prioridade::ALTA, fora); f.entrar("segure", Prioridade::ALTA, fora);
    CHECA(!f.tick(1000, true, t, corta));
    CHECA(f.tick(1200, true, t, corta) && corta && t == "plano");
    CHECA(!f.tick(2500, true, t, corta));                       // ALTA não corta ALTA
    CHECA(f.tick(2600, false, t, corta) && t == "segure" && !corta);
    CHECA(f.tick(3800, false, t, corta) && t == "comum 2"); }
  { F f;                                                        // transbordo
    CHECA(f.entrar("baixa", Prioridade::BAIXA, fora) && f.entrar("n1", Prioridade::NORMAL, fora) && f.entrar("n2", Prioridade::NORMAL, fora));
    CHECA(!f.entrar("n3", Prioridade::NORMAL, fora) && fora == "baixa");
    CHECA(!f.entrar("n4", Prioridade::NORMAL, fora) && fora == "n1");
    CHECA(!f.entrar("solta", Prioridade::BAIXA, fora) && fora == "solta");
    CHECA(!f.entrar("plano", Prioridade::ALTA, fora) && fora == "n2" && f.esperando() == 3);
    CHECA(f.tick(0, false, t, corta) && t == "plano");
    CHECA(f.tick(1200, false, t, corta) && t == "n3");
    CHECA(f.tick(2400, false, t, corta) && t == "n4" && f.esperando() == 0); }
}

int main(int argc, char** argv) {
  if (argc < 3) { std::printf("uso: voz_test voz.json temporario.wav [gravacao.wav]\n"); return 2; }
  testeBuffer();
  testePinos();
  testeQuadros(argv[1]);
  testeVad(argv[2]);
  testeSessaoMic();
  testeRecepcao();
  testeToque();
  testeFala();
  if (argc > 3) {
    Pcm p;
    if (!lerWav(argv[3], p)) { std::printf("precisa ser WAV PCM 16 kHz mono 16 bits\n"); return 2; }
    vad::Vad v;
    for (auto& x : rodarVad(p, v)) std::printf("fala de %.2f a %.2f s\n", x.inicio, x.fim);
  }
  if (falhas) { std::printf("%d falha(s)\n", falhas); return 1; }
  std::printf("voz ok: buffer, VAD, quadros e vetor, sessoes, duplo toque e fila de fala\n");
  return 0;
}
