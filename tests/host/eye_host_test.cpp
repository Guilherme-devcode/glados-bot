#include "Arduino.h"
#include "Adafruit_SSD1306.h"
#define private public
#include "icons.cpp"
#include "eye.cpp"
#include <cstdio>
#include <cstring>
static void dump(Adafruit_SSD1306& d) { for (int i=0;i<128*64;i++) putchar(d.fb[i]?'1':'0'); putchar('\n'); }
int main(int argc, char** argv) {
  Adafruit_SSD1306 d; memset(d.fb,0,sizeof d.fb);
  GladosEye eye(&d); eye.begin(); eye.nextBlink_=eye.nextWander_=eye.nextJit_=0xFFFFFFFFUL;
  if (argc > 1 && !strcmp(argv[1], "icons")) {
    icons::setClockOverride(12.0f*3600+25*60);
    auto run2 = [&](int n){ for (int i=0;i<n;i++){ g_ms += 33; eye.tick(g_ms); dump(d);} };
    eye.showIcon("trofeu", nullptr, 2400); eye.showIcon("agenda", "Reuniao 15h", 3000); eye.showIcon("pr", "PR #42 aprovado", 3000); eye.showIcon("relogio", nullptr, 1500);
    run2(330);
    return 0;
  }
  const EyeExpression seq[] = {EyeExpression::BRAVA, EyeExpression::FELIZ, EyeExpression::SURPRESA, EyeExpression::CURIOSA,
    EyeExpression::ENTEDIADA, EyeExpression::SONO, EyeExpression::CARINHOSA, EyeExpression::NORMAL};
  auto run = [&](int n){ for (int i=0;i<n;i++){ g_ms += 33; eye.tick(g_ms); dump(d);} };
  for (auto e : seq) { eye.setExpression(e); run(18); }
  eye.setLook(8,-5); run(12);
  eye.setSpeaking(true); run(20); eye.setSpeaking(false); run(10);
  eye.setPetMode(true); run(20);
  eye.setLook(-6,4); run(10);
  eye.blinkNow(); run(12);
  eye.setPetMode(false); run(20);
}
