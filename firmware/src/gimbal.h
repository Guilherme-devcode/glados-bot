#pragma once
// gimbal.h — gimbal 2-DOF (2x MG90S) que segue o olhar.
// Movimento suave: os servos andam poucos graus por tick, em vez
// de pular direto para o alvo. Centraliza ao ligar.
#include <Arduino.h>
#include <ESP32Servo.h>
#include "config.h"

class Gimbal {
 public:
  Gimbal();
  void begin();
  void center();
  void look(int x, int y);  // x: -10..10, y: -8..8, igual ao olho
  void setEnabled(bool enabled);
  bool enabled() const { return enabled_; }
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
};
