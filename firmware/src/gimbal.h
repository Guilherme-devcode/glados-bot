#pragma once
// gimbal.h — gimbal 2-DOF (2x MG90S) que segue o olhar.
// Movimento suave: os servos andam poucos graus por tick, em vez
// de pular direto para o alvo. Centraliza ao ligar.
#include <Arduino.h>
#include <ESP32Servo.h>
#include "config.h"

struct GStep { signed char dpan, dtilt; unsigned char ticks; };  // ticks de 20 ms

// Gestos curtos, não bloqueantes, somados ao olhar atual.
enum class GimbalGesture { CONCORDAR, NEGAR, TREMER, CAIR, CURIOSA, PULO };

class Gimbal {
 public:
  Gimbal();
  void begin();
  void center();
  void look(int x, int y);  // x: -10..10, y: -8..8, igual ao olho
  void setEnabled(bool enabled);
  bool enabled() const { return enabled_; }
  void gesture(GimbalGesture g);  // balança a cabeça (sem bloquear)
  bool gesturing() const { return gStep_ >= 0; }
  void tick();  // chama no loop; move SERVO_STEP_DEG por vez
  int pan() const { return currentPan_; }
  int tilt() const { return currentTilt_; }

 private:
  Servo pan_, tilt_;
  int targetPan_ = SERVO_PAN_CENTER;
  int targetTilt_ = SERVO_TILT_CENTER;
  int currentPan_ = SERVO_PAN_CENTER;
  int currentTilt_ = SERVO_TILT_CENTER;
  bool enabled_ = true;
  const GStep* gSteps_ = nullptr;
  int gStep_ = -1, gN_ = 0, gWait_ = 0;
  int offPan_ = 0, offTilt_ = 0;
};
