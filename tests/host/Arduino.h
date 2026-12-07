#pragma once
#include <cmath>
static unsigned long g_ms = 1000;
static unsigned long millis() { return g_ms; }
static long random(long n) { return n / 3; }       // random(3)=1 -> jitter 0; random(100)=33 -> sem dupla
static long random(long a, long b) { (void)b; return a; }
template<class T> T constrain(T v, T a, T b) { return v<a?a:(v>b?b:v); }
