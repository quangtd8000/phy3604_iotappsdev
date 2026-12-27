#pragma once
#include <Arduino.h>
#define WL_CONNECTED 3
#define WIFI_STA 1
struct IPAddress { String toString() { return "0.0.0.0"; } };
struct HostWiFi {
  int status() { return 0; }
  void mode(int) {}
  void begin(const char*, const char*, int = 0) {}
  IPAddress localIP() { return {}; }
};
extern HostWiFi WiFi;
struct WiFiClient {};
