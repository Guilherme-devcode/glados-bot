#include "Arduino.h"
#include "Adafruit_SSD1306.h"
#include "icons.cpp"
#include <cstdio>
int main() { Adafruit_SSD1306 d; icons::setClockOverride(12.0f*3600+25*60);
  for (int i = 0; i < icons::count(); i++) { d.clearDisplay(); icons::draw(&d, i, 1.0f, 64, 32, 1.0f); }
  printf("%d icones ok\n", icons::count()); char b[32]; icons::sanitize("Pull request #42 aprovado!", b, 32); puts(b); return 0; }
