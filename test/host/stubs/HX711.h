#pragma once
#include <Arduino.h>
struct HX711 {
  void begin(int, int) {}
  bool is_ready();
  long read();
};
