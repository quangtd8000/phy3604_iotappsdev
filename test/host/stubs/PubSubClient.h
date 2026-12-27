#pragma once
#include <WiFi.h>
struct PubSubClient {
  PubSubClient(WiFiClient&) {}
  bool connected() { return false; }
  bool connect(const char*, const char*, const char*, const char*, int, bool, const char*) { return false; }
  bool subscribe(const char*) { return true; }
  bool publish(const char*, const char*, bool = false) { return true; }
  int state() { return 0; }
  void loop() {}
  void setServer(const char*, int) {}
  void setCallback(void (*)(char*, byte*, unsigned)) {}
  void setBufferSize(int) {}
};
