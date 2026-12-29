#pragma once
#include <cmath>
static unsigned long g_ms = 1000;
static unsigned long millis() { return g_ms; }
static unsigned long g_sorte = 0;                       // != 0: random() varia de verdade
static long sorteia(long n) { g_sorte = g_sorte * 1103515245UL + 12345UL; return (long)((g_sorte >> 16) % (unsigned long)(n > 0 ? n : 1)); }
static long random(long n) { return g_sorte ? sorteia(n) : n / 3; }       // random(3)=1 -> jitter 0; random(100)=33 -> sem dupla
static long random(long a, long b) { return g_sorte ? a + sorteia(b - a) : a; }
template<class T> T constrain(T v, T a, T b) { return v<a?a:(v>b?b:v); }
