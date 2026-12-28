#pragma once
#include <map>
#include <string>
struct Preferences {
  std::map<std::string, float> kv;
  bool begin(const char*, bool) { return true; }
  float getFloat(const char* k, float d) { return kv.count(k) ? kv[k] : d; }
  void putFloat(const char* k, float v) { kv[k] = v; }
  void remove(const char* k) { kv.erase(k); }
};
