// gimbal.cpp
#include "gimbal.h"

Gimbal::Gimbal() {}

void Gimbal::begin() {
  pan_.attach(SERVO_PAN_PIN);
  tilt_.attach(SERVO_TILT_PIN);
  center();
}

void Gimbal::center() {
  targetPan_ = SERVO_PAN_CENTER;
  targetTilt_ = SERVO_TILT_CENTER;
}

void Gimbal::look(int x, int y) {
  x = constrain(x, -10, 10);
  y = constrain(y, -8, 8);
  targetPan_ = constrain(SERVO_PAN_CENTER - x * 3, SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);
  targetTilt_ = constrain(SERVO_TILT_CENTER + y * 3, SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);
}

void Gimbal::setEnabled(bool enabled) {
  enabled_ = enabled;
  if (!enabled_) center();
}

static int passo(int atual, int alvo) {
  if (atual == alvo) return atual;
  int d = alvo - atual;
  if (d > SERVO_STEP_DEG) return atual + SERVO_STEP_DEG;
  if (d < -SERVO_STEP_DEG) return atual - SERVO_STEP_DEG;
  return alvo;
}

void Gimbal::tick() {
  if (!enabled_) return;
  currentPan_ = passo(currentPan_, targetPan_);
  currentTilt_ = passo(currentTilt_, targetTilt_);
  pan_.write(currentPan_);
  tilt_.write(currentTilt_);
}
