#pragma once
// gimbal.h — gimbal 2-DOF (2x MG90S). O movimento está em gimbal_logic.h; aqui, só os servos.
#include <Arduino.h>
#include <ESP32Servo.h>
#include "config.h"
#include "gimbal_logic.h"

class Gimbal {
 public:
  void begin();
  void look(int x, int y) { p_.olhar(x, y); }  // x: -10..10, y: -8..8, igual ao olho
  void mirar(float graus, float y) { p_.mirar(graus, y); }  // depois de postura()
  float aDireita() const { return -p_.pan(); }  // graus
  void postura(int x, int y) { p_.postura(x, y); }
  void setEnabled(bool enabled) { enabled_ = enabled; }
  void gesture(GimbalGesture g) { p_.gesto(g); }  // sem bloquear
  bool gesturing() const { return p_.gesticulando(); }
  bool dancando() const { return p_.dancando(); }
  void falando(bool sim, float nivel) { p_.falando(sim, nivel, random(1000) / 1000.0f); }
  void quieta(bool q) { p_.quieta(q); }
  bool andando() const { return p_.andando(); }
  // 0 suave, 1 normal, 2 amplo.
  void amplitude(int nivel) { p_.amplitude(nivel); }
  int amplitude() const { return p_.amplitude(); }
  void tick();  // chama a 50 Hz

 private:
  Servo pan_, tilt_;
  pescoco::Pescoco p_;
  bool enabled_ = true;
  unsigned long antes_ = 0;
  int usPan_ = 0, usTilt_ = 0;
};
