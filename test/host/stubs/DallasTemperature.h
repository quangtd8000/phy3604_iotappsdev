#pragma once
#include <OneWire.h>
#define DEVICE_DISCONNECTED_C -127
extern float g_waterC;
struct DallasTemperature {
  DallasTemperature(OneWire*) {}
  void begin() {}
  void setWaitForConversion(bool) {}
  void requestTemperatures() {}
  float getTempCByIndex(int) { return g_waterC; }
};
