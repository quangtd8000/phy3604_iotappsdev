// Arduino/ESP32 giả lập tối thiểu để chạy src/main.cpp trên máy tính (không cần board).
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <string>
#include <vector>

typedef uint8_t byte;
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define HEX 16
#define ESP_ARDUINO_VERSION_MAJOR 2
#define constrain(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))
using std::max;
using std::min;
using std::isnan;

class String : public std::string {
 public:
  using std::string::string;
  String() {}
  String(const std::string& s) : std::string(s) {}
  explicit String(uint32_t v, int base = 10) {
    char b[16];
    snprintf(b, sizeof b, base == HEX ? "%x" : "%u", v);
    assign(b);
  }
  explicit String(long v) : std::string(std::to_string(v)) {}
};

// ---- Đồng hồ và chân GPIO do bài test điều khiển ----
extern uint32_t g_ms;
extern int g_pin[32];
void hostTick(uint32_t ms);  // tiến thời gian + mô hình vật lý
inline uint32_t millis() { return g_ms; }
inline void delay(uint32_t ms) { hostTick(ms); }
inline void delayMicroseconds(uint32_t) {}
inline void pinMode(int, int) {}
inline void digitalWrite(int p, int v) { g_pin[p] = v; }
inline int digitalRead(int p) { return g_pin[p]; }
inline long random(long a, long b) { return a + rand() % (b - a); }
inline size_t hostStrlcpy(char* d, const char* s, size_t n) {
  if (n) { strncpy(d, s, n - 1); d[n - 1] = 0; }
  return strlen(s);
}
#define strlcpy hostStrlcpy

struct HostSerial {
  std::string in, out;
  void begin(long) {}
  int available() { return (int)in.size(); }
  int read() { int c = in[0]; in.erase(0, 1); return c; }
  void println(const char* s) { out += s; out += '\n'; }
  void printf(const char* f, ...) {
    char b[512];
    va_list a;
    va_start(a, f);
    vsnprintf(b, sizeof b, f, a);
    va_end(a);
    out += b;
  }
};
extern HostSerial Serial;

struct HostEsp { uint64_t getEfuseMac() { return 1; } };
extern HostEsp ESP;

// ---- FreeRTOS ----
struct HostQueue { size_t cap, item; std::deque<std::vector<char>> q; };
typedef HostQueue* QueueHandle_t;
typedef void* TaskHandle_t;
#define pdTRUE 1
#define pdMS_TO_TICKS(x) (x)
inline QueueHandle_t xQueueCreate(size_t n, size_t s) { return new HostQueue{n, s, {}}; }
inline int xQueueSend(QueueHandle_t h, const void* p, int) {
  if (h->q.size() >= h->cap) return 0;
  h->q.emplace_back((const char*)p, (const char*)p + h->item);
  return 1;
}
inline int xQueueOverwrite(QueueHandle_t h, const void* p) { h->q.clear(); return xQueueSend(h, p, 0); }
inline int xQueueReset(QueueHandle_t h) { h->q.clear(); return 1; }
inline int xQueueReceive(QueueHandle_t h, void* p, int) {
  if (h->q.empty()) return 0;
  memcpy(p, h->q.front().data(), h->item);
  h->q.pop_front();
  return 1;
}
inline void vTaskDelay(int) {}
inline int xTaskCreate(void (*)(void*), const char*, int, void*, int, TaskHandle_t*) { return 1; }

enum esp_reset_reason_t { ESP_RST_POWERON = 1, ESP_RST_PANIC = 4, ESP_RST_INT_WDT, ESP_RST_TASK_WDT, ESP_RST_WDT, ESP_RST_BROWNOUT = 9 };
extern esp_reset_reason_t g_resetReason;
inline esp_reset_reason_t esp_reset_reason() { return g_resetReason; }
#define RTC_NOINIT_ATTR
inline void enableLoopWDT() {}
