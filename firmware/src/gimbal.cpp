// gimbal.cpp
#include "gimbal.h"

// Pulso em microssegundos, e não em graus inteiros: um grau são ~10 us, e o passo de 1 grau aparecia.
static const int US_MIN = 544, US_MAX = 2400;
static int pulso(float graus) {
  graus = constrain(graus, (float)SERVO_MIN_ANGLE, (float)SERVO_MAX_ANGLE);
  return US_MIN + (int)(graus * (US_MAX - US_MIN) / 180.0f + 0.5f);
}

void Gimbal::begin() {
  pan_.attach(SERVO_PAN_PIN, US_MIN, US_MAX);
  tilt_.attach(SERVO_TILT_PIN, US_MIN, US_MAX);
}

void Gimbal::tick() {
  const unsigned long agora = millis();
  const float dt = antes_ ? (agora - antes_) / 1000.0f : 0.02f;
  antes_ = agora;
  if (!enabled_) return;
  p_.tick(dt);
  // Menos de 1/4 de grau não vale um tranco no motor.
  const int a = pulso(SERVO_PAN_CENTER + p_.pan()), b = pulso(SERVO_TILT_CENTER + p_.tilt());
  if (abs(a - usPan_) > 2) { usPan_ = a; pan_.writeMicroseconds(a); }
  if (abs(b - usTilt_) > 2) { usTilt_ = b; tilt_.writeMicroseconds(b); }
}
