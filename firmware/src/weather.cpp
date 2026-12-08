// weather.cpp — não testado em hardware.
#include "weather.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "config.h"

static bool numeroApos(const String& corpo, const char* chave, float& out) {
  int i = corpo.indexOf(chave);
  if (i < 0) return false;
  i += strlen(chave);
  int j = i;
  while (j < (int)corpo.length() && (isdigit(corpo[j]) || corpo[j] == '.' || corpo[j] == '-')) j++;
  if (j == i) return false;
  out = corpo.substring(i, j).toFloat();
  return true;
}

Clima weatherFetch() {
  Clima c;
  if (WiFi.status() != WL_CONNECTED) return c;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String url = String("https://api.open-meteo.com/v1/forecast?latitude=") + WEATHER_LAT +
               "&longitude=" + WEATHER_LON + "&current=temperature_2m,weather_code&timezone=auto";
  if (!http.begin(client, url)) return c;
  http.setTimeout(4000);
  if (http.GET() == 200) {
    String corpo = http.getString();
    // A seção "current" vem depois de "current_units"; procura a partir dela.
    int k = corpo.lastIndexOf("\"current\":");
    String cur = k >= 0 ? corpo.substring(k) : corpo;
    float t, w;
    if (numeroApos(cur, "\"temperature_2m\":", t) && numeroApos(cur, "\"weather_code\":", w)) {
      c.ok = true; c.temp = t; c.codigo = (int)w;
    }
  }
  http.end();
  return c;
}
