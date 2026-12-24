# Pedidos da frente B para a integração

O diff no fim liga a voz à ponte, ao botão e ao Serial. Ele foi aplicado numa cópia desta branch:
compila com e sem pinos, e `voz` e `voz bipe` respondem no QEMU. **O caminho pela rede não foi
exercitado** (o QEMU não tem Wi-Fi); só a lógica, no PC, com transporte falso.

Aplicar a partir da raiz do repositório:

```bash
sed -n '/^```diff$/,/^```$/p' docs/pedidos/b.md | sed '1d;$d' > /tmp/b.diff
git apply --3way /tmp/b.diff
```

| Arquivo | O que muda |
| --- | --- |
| `ponte.h/.cpp` | `WStype_BIN`, envio binário, HMAC cru, repasse de `voz.*`/`fala.*`, aviso de queda, e `ws.loop()` só quando o alto-falante tem espaço |
| `botao.cpp` | usa `toque.h`; duplo toque chama `vozOuvir()`; saem os `delay(500)` |
| `ponte_ui.cpp` | o plano esperando o botão fala com prioridade ALTA |
| `rotinas.cpp` | comentário de tédio com prioridade BAIXA |
| `comandos.cpp` | `voz` e `voz bipe` |
| `app.h` | sai `animarPor()`, que ninguém mais usa |

`main.cpp` não precisa mudar: `audioBegin/Tick` e `vozBegin/Tick` já estão lá, e `vozTick()` chama `falaTick()`.

## O que mudou para quem chamava o `falar()` bloqueante

| Onde | Efeito | Situação |
| --- | --- | --- |
| `botao.cpp`, gesto | os 1,2 s de fala + `delay(500)` impediam trocar de modo várias vezes num aceno | o diff põe 2 s entre gestos. **Sem o diff, um aceno longo com `GESTURE_PIN` ligado troca de modo a cada 0,5 s** |
| `botao.cpp`, segurar | uma vez por aperto, como antes | ok |
| `ponte_ui.cpp`, `CONFIRMAR` | duas falas seguidas entram na fila; antes o botão ficava 2,4 s sem ser lido | ok |
| `setup()` | a saudação sai no Serial na hora e o olho a acompanha já dentro do `loop()` | ok |
| `rotinas.cpp` | já testava `eye.isSpeaking()`, que agora cobre a fala inteira | ok |
| `comandos.cpp` | comandos em rajada respondem em ordem, um a cada 1,2 s; textos que usam `Serial.println` direto (como `ponte`) passam na frente | ok |

## Para a frente D

`vozEstado()` (voz_cliente.h) devolve `PARADA`, `OUVINDO`, `ENVIANDO` ou `PENSANDO`, e `audioNivel()` (audio.h) o
nível de 0 a 1. Ligar os dois ao rosto em `rostoTick()` do `main.cpp`.

## Para a frente C (ponte)

- PCM little-endian; quadro nunca vazio; `sessao` em `^[a-z0-9-]{1,16}$`.
- `voz.texto` deve repetir a `sessao` do `voz.inicio`; o robô ignora as outras.
- Mandar a fala no ritmo do áudio, com no máximo ~0,8 s de folga. O robô aguenta mais (segura o TCP), mas aí as mensagens de tarefa atrasam junto.
- Mandar `tarefa.fim` (texto) antes de `fala.inicio`, para o texto e o áudio saírem juntos.
- Sessão de microfone sem `voz.fim` precisa expirar: se a rede cai, ele não vem.
- Uma `fala.inicio` que chega enquanto o usuário fala é ignorada; o texto aparece normalmente.

## Documentos

`README.md` (linhas da voz e do `voice.h`) e `docs/ARCHITECTURE.md` (linhas do `voice.h` e de
`audio.*`/`voz_cliente.*`) ainda dizem que a voz é gancho vazio: apontar para `docs/VOZ.md`.

## Diff

```diff
diff --git a/firmware/src/app.h b/firmware/src/app.h
index 124fd56..989f520 100644
--- a/firmware/src/app.h
+++ b/firmware/src/app.h
@@ -4,7 +4,7 @@
 //   comandos.cpp  Serial, comandos de controle, NLU e responder()
 //   botao.cpp     BOOT (tapinha, modo, confirmação da ponte) e gesto
 //   ponte_ui.cpp  eventos da ponte viram rosto e fala
-//   fala.cpp      falar() e animação durante a fala
+//   fala.cpp      falar() sem travar o loop (fila; ver fala.h)
 //   rotinas.cpp   ícones, pomodoro, reunião, madrugada, falas espontâneas
 #include <Arduino.h>
 #include <Adafruit_SSD1306.h>
@@ -35,7 +35,6 @@ extern Ponte ponte;  // tarefas no PC pelo Claude Code (ver ponte.h)
 // ---------- fala.cpp ----------
 void falar(const String& texto);
 void falarAleatoria();
-void animarPor(unsigned long ms);
 void gimbalTick(unsigned long agora);  // move os servos a 50 Hz
 
 // ---------- rotinas.cpp ----------
diff --git a/firmware/src/botao.cpp b/firmware/src/botao.cpp
index f0f5f25..e93b50f 100644
--- a/firmware/src/botao.cpp
+++ b/firmware/src/botao.cpp
@@ -1,9 +1,10 @@
-// botao.cpp — BOOT (tapinha, troca de modo, confirmação da ponte) e gesto.
+// botao.cpp — BOOT (tapinha, duplo toque, troca de modo, confirmação da ponte) e gesto.
+// Quem distingue os toques é o toque.h (testado no PC); aqui só se decide o que fazer.
 #include "app.h"
+#include "toque.h"
+#include "voz_cliente.h"
 
-static unsigned long botaoInicio = 0;
-static bool botaoSegurando = false;
-static bool botaoLongoFeito = false;
+static toque::Detector detector;
 
 static void tapinha() {
   if (memory.affinity() > 20) {
@@ -25,11 +26,8 @@ void botaoBegin() {
 }
 
 void botaoTick(unsigned long agora) {
-  // Botão BOOT: toque curto = tapinha; segurar 2 s = troca de modo
-  if (digitalRead(BUTTON_PIN) == LOW) {
-    if (!botaoSegurando) { botaoSegurando = true; botaoInicio = agora; botaoLongoFeito = false; }
-    else if (!botaoLongoFeito && agora - botaoInicio > BUTTON_HOLD_MS) {
-      botaoLongoFeito = true;
+  switch (detector.tick(digitalRead(BUTTON_PIN) == LOW, agora, ponte.aguardandoConfirmacao())) {
+    case toque::Ev::LONGO:
       if (ponte.aguardandoConfirmacao()) {
         // Única forma de aprovar uma tarefa que altera arquivos no PC.
         ponte.aprovar();
@@ -38,18 +36,20 @@ void botaoTick(unsigned long agora) {
       } else {
         trocarModo();
       }
-      delay(500);
-    }
-  } else {
-    // Com um plano esperando o botão, toque curto não vira tapinha (evita confusão).
-    if (botaoSegurando && !botaoLongoFeito && !ponte.aguardandoConfirmacao() &&
-        feat::classificarToque(agora - botaoInicio) == feat::TOQUE_TAPINHA) tapinha();
-    botaoSegurando = false;
+      break;
+    case toque::Ev::DUPLO:
+      if (!vozOuvir()) tapinha();  // sem microfone, dois toques são só carinho repetido
+      break;
+    case toque::Ev::SIMPLES:
+      tapinha();
+      break;
+    default: break;
   }
 
-  // Gesto (se ligado): aceno troca de modo
-  if (GESTURE_PIN >= 0 && digitalRead(GESTURE_PIN) == HIGH) {
+  // Gesto (se ligado): aceno troca de modo; 2 s até valer outro.
+  static unsigned long proximoGesto = 0;
+  if (GESTURE_PIN >= 0 && agora >= proximoGesto && digitalRead(GESTURE_PIN) == HIGH) {
+    proximoGesto = agora + 2000;
     trocarModo();
-    delay(500);
   }
 }
diff --git a/firmware/src/comandos.cpp b/firmware/src/comandos.cpp
index f8631d9..4fc3ff3 100644
--- a/firmware/src/comandos.cpp
+++ b/firmware/src/comandos.cpp
@@ -4,6 +4,7 @@
 #include "app.h"
 #include "nlu.h"
 #include "voice.h"
+#include "voz_cliente.h"
 #include "weather.h"
 #if __has_include("llm_client.h")  // legado: some quando a frente A remover o arquivo
 #include "llm_client.h"
@@ -282,7 +283,7 @@ void mostrarAjuda() {
   Serial.println(F("que horas sao | que dia e hoje | timer 5 minutos | lembrete <texto>"));
   Serial.println(F("lembre que <chave> é <valor> | o que voce sabe sobre mim"));
   Serial.println(F("meu nome e <nome> | me conta uma piada | quanto e 12 * 8 | clima"));
-  Serial.println(F("ponte | ponte acoes | ponte <acao> [repo] [texto] | ponte nao | ponte ajuda"));
+  Serial.println(F("ponte | ponte acoes | ponte <acao> [repo] [texto] | ponte nao | ponte ajuda | voz | voz bipe"));
 }
 
 void trocarModo() {
@@ -505,6 +506,9 @@ void comandosTick() {
         String r;
         if (!ponte.comandoSerial(linha, r)) falar(GLADOS_DIZ(G_PONTE_SO_BOTAO));  // "ponte sim"
         else if (r.length()) Serial.println(r);
+      } else if (baixa == "voz" || baixa.startsWith("voz ")) {
+        String r;
+        Serial.println(vozComandoSerial(baixa, r) ? r : String("use: voz | voz bipe"));
       } else if (!processarControle(baixa)) {
         responder(linha);
       }
diff --git a/firmware/src/ponte.cpp b/firmware/src/ponte.cpp
index 75a375b..5e5fe37 100644
--- a/firmware/src/ponte.cpp
+++ b/firmware/src/ponte.cpp
@@ -20,6 +20,7 @@
 #include <time.h>
 #include "mbedtls/md.h"
 #include "config.h"
+#include "voz_cliente.h"
 
 static WebSocketsClient ws;
 static Ponte* self = nullptr;
@@ -30,10 +31,17 @@ static void aoEventoWs(WStype_t tipo, uint8_t* dados, size_t n) {
     case WStype_CONNECTED: self->aoConectar(); break;
     case WStype_DISCONNECTED: self->aoDesconectar(); break;
     case WStype_TEXT: self->aoReceber((const char*)dados, n); break;
+    case WStype_BIN: self->aoReceberBinario(dados, n); break;
     default: break;
   }
 }
 
+// ---------- voz: ligação com voz_cliente.cpp ----------
+static bool vozPronta() { return self && self->pronta(); }
+static bool vozJson(const char* tipo, const char* dados) { return self && self->enviarVoz(tipo, dados); }
+static bool vozBinario(const uint8_t* b, size_t n) { return self && self->enviarBinario(b, n); }
+static bool vozHmac(const uint8_t* b, size_t n, uint8_t s[32]) { return self && self->hmacBruto(b, n, s); }
+
 // ---------- NVS ----------
 void Ponte::carregar() {
   Preferences p;
@@ -49,6 +57,12 @@ void Ponte::carregar() {
 void Ponte::begin() {
   self = this;
   carregar();
+  VozTransporte t;
+  t.pronta = vozPronta;
+  t.enviarJson = vozJson;
+  t.enviarBinario = vozBinario;
+  t.hmac = vozHmac;
+  vozLigar(t);
   if (!chaveOk_) {
     Serial.println(F("Ponte: sem chave. No PC rode 'npm run parear' e digite aqui 'ponte chave <hex>'."));
   }
@@ -97,7 +111,7 @@ void Ponte::tick(unsigned long agora) {
     if (host_.length() == 0) return;
     iniciarWs();
   }
-  ws.loop();
+  if (vozPodeReceber()) ws.loop();  // alto-falante cheio: o TCP segura a ponte por ~40 ms
   if (aguardando_ && (long)(agora - prazoConfirmacao_) > 0) {
     Serial.println(F("Ponte: tempo de confirmacao acabou; plano recusado."));
     recusar();
@@ -115,6 +129,7 @@ void Ponte::aoDesconectar() {
   conectada_ = false;
   pronta_ = false;
   aguardando_ = false;
+  vozAoDesconectar();
   if (estava) {
     PonteEvento ev;
     ev.tipo = PonteEventoTipo::DESCONECTADA;
@@ -131,6 +146,23 @@ void Ponte::hmacHex(const std::string& texto, char out[65]) const {
   memcpy(out, h.c_str(), 65);
 }
 
+bool Ponte::hmacBruto(const uint8_t* dados, size_t n, uint8_t saida[32]) const {
+  if (!chaveOk_) return false;
+  const mbedtls_md_info_t* info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
+  return mbedtls_md_hmac(info, chave_, ponteproto::CHAVE_BYTES, dados, n, saida) == 0;
+}
+
+bool Ponte::enviarVoz(const char* tipo, const char* dadosJson) {
+  return pronta_ && strncmp(tipo, "voz.", 4) == 0 && enviar(tipo, dadosJson);
+}
+
+bool Ponte::enviarBinario(const uint8_t* dados, size_t n) { return pronta_ && ws.sendBIN(dados, n); }
+
+// O quadro binário traz a própria assinatura; quem confere é a sessão de fala.
+void Ponte::aoReceberBinario(const uint8_t* dados, size_t n) {
+  if (pronta_) vozAoReceberBinario(dados, n);
+}
+
 bool Ponte::enviar(const char* tipo, const String& dadosJson) {
   if (!conectada_) return false;
   uint8_t r[12];
@@ -178,6 +210,8 @@ void Ponte::aoReceber(const char* dados, size_t n) {
   if (!ehOla && !ponteproto::relogioOk(ts, agoraS())) { Serial.println(F("Ponte: relogio fora da janela.")); return; }
   if (!guarda_.registrar(nonce)) { Serial.println(F("Ponte: mensagem repetida descartada.")); return; }
 
+  if (vozAoReceberJson(tipo, corpo)) return;  // voz.* e fala.*
+
   JsonDocument c;
   if (deserializeJson(c, corpo)) return;
 
diff --git a/firmware/src/ponte.h b/firmware/src/ponte.h
index 5584361..4dc2843 100644
--- a/firmware/src/ponte.h
+++ b/firmware/src/ponte.h
@@ -62,6 +62,13 @@ class Ponte {
   void aoConectar();
   void aoDesconectar();
   void aoReceber(const char* dados, size_t n);
+  void aoReceberBinario(const uint8_t* dados, size_t n);
+
+  // usado pela voz (voz_cliente.h): mesmo envelope assinado e a chave do pareamento,
+  // que não sai desta classe
+  bool enviarVoz(const char* tipo, const char* dadosJson);
+  bool enviarBinario(const uint8_t* dados, size_t n);
+  bool hmacBruto(const uint8_t* dados, size_t n, uint8_t saida[32]) const;
 
  private:
   bool chaveOk_ = false;
diff --git a/firmware/src/ponte_ui.cpp b/firmware/src/ponte_ui.cpp
index 99e69c9..f993ed1 100644
--- a/firmware/src/ponte_ui.cpp
+++ b/firmware/src/ponte_ui.cpp
@@ -1,5 +1,6 @@
 // ponte_ui.cpp — eventos da ponte com o PC viram ícone, emoção e fala.
 #include "app.h"
+#include "fala.h"
 
 // ---------- ponte com o PC ----------
 static void emocaoDeTexto(const String& e) {
@@ -31,8 +32,9 @@ static void tratarPonte(const PonteEvento& ev) {
       emotions.trigger(EmotionTrigger::NOVIDADE);
       mostrarIcone("alerta", "SEGURE BOOT");
       Serial.println(String("[ponte] ") + ev.acao + (ev.repo.length() ? String(" em " + ev.repo) : String("")) + ": " + ev.texto);
-      falar(ev.texto);
-      falar(GLADOS_DIZ(G_PONTE_CONFIRMAR));
+      // ALTA: passa na frente de qualquer conversa, porque o plano tem prazo.
+      falarCom(ev.texto, fala::Prioridade::ALTA);
+      falarCom(GLADOS_DIZ(G_PONTE_CONFIRMAR), fala::Prioridade::ALTA);
       break;
     case PonteEventoTipo::FIM:
       emotions.trigger(ev.sucesso ? EmotionTrigger::SUCESSO : EmotionTrigger::FALHA);
diff --git a/firmware/src/rotinas.cpp b/firmware/src/rotinas.cpp
index dd8057d..b9582cb 100644
--- a/firmware/src/rotinas.cpp
+++ b/firmware/src/rotinas.cpp
@@ -1,6 +1,7 @@
 // rotinas.cpp — o que acontece sozinho: ícones, avisos, marcos, pomodoro,
 // reunião, madrugada e falas espontâneas.
 #include "app.h"
+#include "fala.h"
 
 feat::Pomodoro pomo;
 feat::Reuniao reuniao;
@@ -132,7 +133,7 @@ void rotinasTick(unsigned long agora) {
       proximoIdle = agora + 2000;
     }
     if (agora >= proximoIdle) {
-      falar(GLADOS_DIZ(G_IDLE));
+      falarCom(GLADOS_DIZ(G_IDLE), fala::Prioridade::BAIXA);
       eye.setExpression(emotions.eyeExpression());
       proximoIdle = agora + random(90000, 180000);
     }
```
