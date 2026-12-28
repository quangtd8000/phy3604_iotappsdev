#pragma once
struct ESP32PWM { static void allocateTimer(int) {} };
struct Servo {
  void setPeriodHertz(int) {}
  void attach(int, int, int) {}
  void write(int) {}
};
