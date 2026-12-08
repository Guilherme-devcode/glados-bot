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

// Cada passo: deslocamento (graus) em relação ao olhar e quantos ticks segura.
static const GStep kConcordar[] = {{0, 9, 5}, {0, -3, 5}, {0, 9, 5}, {0, 0, 4}};
static const GStep kNegar[] = {{12, 0, 5}, {-12, 0, 6}, {12, 0, 6}, {-8, 0, 5}, {0, 0, 4}};
static const GStep kTremer[] = {{3, 2, 2}, {-3, -2, 2}, {3, -2, 2}, {-3, 2, 2}, {3, 2, 2}, {-3, -2, 2}, {0, 0, 3}};
static const GStep kCair[] = {{0, 6, 10}, {0, 14, 25}, {0, 14, 20}, {0, 0, 8}};
static const GStep kCuriosa[] = {{10, -5, 25}, {-6, -3, 18}, {0, 0, 6}};
static const GStep kPulo[] = {{0, -12, 4}, {0, 4, 5}, {0, 0, 4}};

void Gimbal::gesture(GimbalGesture g) {
  switch (g) {
    case GimbalGesture::CONCORDAR: gSteps_ = kConcordar; gN_ = sizeof(kConcordar) / sizeof(GStep); break;
    case GimbalGesture::NEGAR: gSteps_ = kNegar; gN_ = sizeof(kNegar) / sizeof(GStep); break;
    case GimbalGesture::TREMER: gSteps_ = kTremer; gN_ = sizeof(kTremer) / sizeof(GStep); break;
    case GimbalGesture::CAIR: gSteps_ = kCair; gN_ = sizeof(kCair) / sizeof(GStep); break;
    case GimbalGesture::CURIOSA: gSteps_ = kCuriosa; gN_ = sizeof(kCuriosa) / sizeof(GStep); break;
    case GimbalGesture::PULO: gSteps_ = kPulo; gN_ = sizeof(kPulo) / sizeof(GStep); break;
  }
  gStep_ = 0; gWait_ = gSteps_[0].ticks;
  offPan_ = gSteps_[0].dpan; offTilt_ = gSteps_[0].dtilt;
}

static int passo(int atual, int alvo, int vel) {
  if (atual == alvo) return atual;
  int d = alvo - atual;
  if (d > vel) return atual + vel;
  if (d < -vel) return atual - vel;
  return alvo;
}

void Gimbal::tick() {
  if (!enabled_) return;
  int vel = SERVO_STEP_DEG;
  if (gStep_ >= 0) {
    vel = SERVO_STEP_DEG * 3;  // gestos são mais rápidos que o olhar
    if (--gWait_ <= 0) {
      if (++gStep_ >= gN_) { gStep_ = -1; offPan_ = offTilt_ = 0; }
      else { gWait_ = gSteps_[gStep_].ticks; offPan_ = gSteps_[gStep_].dpan; offTilt_ = gSteps_[gStep_].dtilt; }
    }
  }
  int alvoPan = constrain(targetPan_ + offPan_, SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);
  int alvoTilt = constrain(targetTilt_ + offTilt_, SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);
  currentPan_ = passo(currentPan_, alvoPan, vel);
  currentTilt_ = passo(currentTilt_, alvoTilt, vel);
  pan_.write(currentPan_);
  tilt_.write(currentTilt_);
}
