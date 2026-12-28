// =====================================================================
// FILE TỰ ĐỘNG SINH bởi tools/make_wokwi_sketch.py - KHÔNG SỬA TAY.
// Nguồn: include/config.h + src/main.cpp
// =====================================================================
#define SIMULATION_MODE 1  // Wokwi: mô phỏng khối lượng nước theo relay bơm

// ---------------- include/config.h ----------------
// ===================== Cấu hình hệ thống =====================

// ---- Chế độ mô phỏng ----
// 1 = khối lượng nước được mô phỏng theo relay bơm (dùng cho Wokwi / demo, không cần kéo thanh trượt HX711)
// 0 = đọc loadcell thật qua HX711
#ifndef SIMULATION_MODE
#define SIMULATION_MODE 0
#endif

// ---- Wi-Fi & MQTT ----
// Mạch thật: chép include/secrets.example.h thành include/secrets.h rồi điền Wi-Fi vào đó.
// secrets.h nằm trong .gitignore nên mật khẩu không lên GitHub. Các giá trị dưới đây là mặc định (Wokwi).
#if defined(__has_include) && !SIMULATION_MODE
#if __has_include("secrets.h")
#include "secrets.h"
#endif
#endif

#ifndef WIFI_SSID
#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASS ""
#endif

#ifndef MQTT_HOST
#define MQTT_HOST "broker.hivemq.com"
#endif
#ifndef MQTT_PORT
#define MQTT_PORT 1883
#endif
#ifndef MQTT_USER
#define MQTT_USER ""
#define MQTT_PASS ""
#endif
// Broker công cộng không có mật khẩu: ai biết topic cũng gửi được lệnh. Nên đổi tiền tố thành chuỗi riêng
// (đổi cả trong nodered/flows.json).
#ifndef TOPIC_PREFIX
#define TOPIC_PREFIX "phy3640/quang/coffee"
#endif
#define TOPIC_TELEMETRY TOPIC_PREFIX "/telemetry"
#define TOPIC_COMMAND   TOPIC_PREFIX "/command"
#define TOPIC_STATUS    TOPIC_PREFIX "/status"
#define TELEMETRY_PERIOD_MS 250

// ---- Chân GPIO (Waveshare ESP32-C3-Zero & Wokwi ESP32-C3) ----
// Tránh chân USB (18, 19), chân BOOT (9), LED RGB onboard C3-Zero (10) và UART0 (20, 21).
// GPIO 2 có trở kéo 4.7kΩ lên 3V3 của DS18B20 -> luôn mức HIGH lúc khởi động (đúng chuẩn strapping ESP32-C3).
#define PIN_HX711_DT    0
#define PIN_HX711_SCK   1
#define PIN_DS18B20     2   // 1-Wire DQ (có trở kéo 4.7kΩ lên 3V3)
#define PIN_PUMP        3   // chân S của module relay KY-019 5V (COM-NO đóng ngắt nguồn 5V riêng của bơm)
#define PIN_SERVO       4   // PWM 50Hz -> Servo MG90S đảo vòi
#define PIN_LED         6   // LED chỉ báo trạng thái (qua trở 220Ω)
#define PIN_BTN_TARE    7   // nút Tare (nối GND, INPUT_PULLUP)
#define PIN_BTN_STOP    8   // nút dừng khẩn cấp (nối GND, INPUT_PULLUP, hở mạch khi boot)

// KY-019 (TONGLING 5VDC): HIGH = đóng relay = bơm chạy. Đặt 0 nếu đổi sang module kích mức LOW.
#define PUMP_RELAY_ACTIVE_HIGH 1

// Chip treo (nhiễu mô-tơ) quá số giây này thì tự khởi động lại và nhả relay
#define WATCHDOG_S 2
// Sau đó pha tiếp mẻ dở nếu số cân vẫn khớp với lúc treo. Mất điện hẳn hoặc bấm reset thì không pha tiếp.
#define RESUME_MAX       3       // số lần pha tiếp tối đa trong một mẻ
#define RESUME_SETTLE_MS 3000    // chờ cân ổn định trước khi so số
#define RESUME_DROP_G    5.0f    // nhẹ hơn lúc treo quá mức này -> ly/phin đã bị đụng vào
#define RESUME_GAIN_G    10.0f   // nặng hơn: nước còn chảy trong lúc chip treo
// Lúc relay vừa đóng/cắt là lúc nhiễu mạnh nhất: tạm không đọc cảm biến, không quay servo
#define PUMP_QUIET_MS       100
#define SERVO_AFTER_PUMP_MS 400

// ---- Loadcell 5kg + HX711 ----
// Đã hiệu chuẩn trên loadcell 5kg thật với vật chuẩn 205.3g (delta ~77408). Muốn chỉnh lại: gõ CAL <gam> qua
// Serial, hệ số mới lưu trong flash và được ưu tiên hơn số này.
#define HX711_CAL_FACTOR 377.05f
#define CAL_MIN_G        20.0f   // vật chuẩn nhẹ hơn thì sai số quá lớn
#define CAL_MAX_G        5000.0f
#define TARE_SAMPLES     10      // số mẫu trung bình khi trừ bì (~1s ở 10 SPS)
#define TARE_TIMEOUT_MS  3000
#define SCALE_TIMEOUT_MS 1000    // HX711 im lặng quá thời gian này -> coi như mất cân, ngắt bơm
#define EMA_ALPHA        0.22f   // bộ lọc EMA mượt hơn để giảm nhiễu cho loadcell 5kg
#define FLOW_WINDOW      8       // số mẫu (mỗi 200ms -> cửa sổ ~1.4s) để tính đạo hàm lưu lượng
#define FLOW_SAMPLE_MS   200

// ---- Mô hình bơm khi SIMULATION_MODE = 1 ----
#define SIM_MAX_FLOW_GPS   3.5f   // lưu lượng bơm nhu động mini 3-5V khi relay đóng
#define SIM_PUMP_TAU_S     0.4f   // hằng số thời gian quán tính của bơm + ống
#define SIM_NOISE_G        0.25f  // nhiễu do giọt nước rơi (±g)

// ---- Điều khiển bơm qua relay (Phin nhôm nhỏ ~170 ml) ----
#define PUMP_FLOW_GUESS_GPS 3.0f // lưu lượng giả định đến khi đo được lưu lượng thật (g/s)
#define SLOWDOWN_ZONE_G  8.0f    // còn lại < 8g thì chuyển sang nhấp từng nhịp
#define PULSE_MIN_MS     200     // nhịp ngắn hơn thì relay và ống bơm không kịp đẩy nước
#define PULSE_MAX_MS     1500
#define PULSE_SETTLE_MS  1500    // tắt bơm chờ cân ổn định giữa hai nhịp
#define STOP_OFFSET_G    0.5f    // dừng khi còn thiếu ít hơn mức này
#define MAX_SAFE_WATER_G 130.0f  // giới hạn an toàn chống tràn phin nhôm cỡ nhỏ
#define OVERSHOOT_LIMIT_G 10.0f  // vượt mức nước của giai đoạn quá ngưỡng này -> lỗi
#define CUP_LOST_DROP_G  20.0f   // khối lượng tụt quá ngưỡng này khi đang pha -> ly/phin bị nhấc
#define NO_FLOW_TIMEOUT_MS 15000 // bơm chạy 15s mà khối lượng không tăng -> lỗi (hết nước/không có cốc)
#define DRAWDOWN_DEFAULT_S 240   // Cách A (Ly + Phin đặt chung trên cân): đếm ngược thời gian nhỏ giọt mặc định (4 phút)

// ---- Servo đảo vòi (biên độ hẹp cho miệng phin nhôm ~6.5 cm) ----
#define SERVO_MIN_DEG 35
#define SERVO_MID_DEG 45
#define SERVO_MAX_DEG 55
#define SERVO_STEP_MS 80

// ---- Nhiệt độ nước (bù hao nhiệt 2-4°C qua ống silicone & phin nhôm) ----
#define TEMP_MIN_C 88.0f
#define TEMP_MAX_C 95.0f
#define TEMP_HOLD_MS 6000        // lỗi đọc ngắn hơn mức này (nhiễu bơm) thì giữ số cũ, lâu hơn thì báo mất cảm biến
// 0 = chỉ cảnh báo trên Dashboard (cần khi test bằng nước nguội); 1 = từ chối START khi nước ngoài khoảng trên
#define REQUIRE_TEMP_OK 0

// ---------------- src/main.cpp ----------------
/*
 * PHY3640 - IoT Gravimetric Coffee Brewer (Waveshare ESP32-C3-Zero)
 * ESP32-C3-Zero + HX711 loadcell + DS18B20 + bơm nhu động 5V qua relay KY-019 + servo, MQTT.
 *
 * Điều khiển vòng kín theo khối lượng:
 *   IDLE -> TARING -> BLOOM_POUR -> BLOOM_REST -> POURING -> DRAWDOWN -> DONE
 *   (ERROR khi không có dòng chảy / quá khối lượng / mất cân / nhấc ly; ABORT bằng lệnh STOP hoặc nút dừng)
 *
 * loop() chỉ lo cân, bơm, nút nhấn và không bao giờ chờ mạng. Wi-Fi/MQTT chạy ở task riêng (netTask),
 * hai bên trao đổi qua queue, nên mất mạng giữa mẻ pha không làm chậm việc ngắt bơm hay nút STOP.
 */
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <HX711.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ESP32Servo.h>
#include <Preferences.h>
#include <esp_task_wdt.h>

// ===================== Trạng thái =====================
enum State { ST_IDLE, ST_TARING, ST_BLOOM_POUR, ST_BLOOM_REST, ST_POURING, ST_DRAWDOWN, ST_DONE, ST_ERROR };
static const char* STATE_NAMES[] = {"IDLE", "TARING", "BLOOM_POUR", "BLOOM_REST", "POURING", "DRAWDOWN", "DONE", "ERROR"};

struct Recipe {
  char name[32] = "Phin_Sua_Da";
  float doseG = 22.0f;
  float ratio = 4.0f;
  float bloomG = 28.0f;
  uint32_t bloomS = 40;
  uint32_t drawdownS = DRAWDOWN_DEFAULT_S;
  float targetG() const { return doseG * ratio; }
};
Recipe recipe;

// Lệnh từ MQTT (netTask) gửi sang loop() qua queue
enum CmdType { CMD_START, CMD_STOP, CMD_TARE, CMD_CAL, CMD_CAL_RESET };
struct Command {
  CmdType type;
  Recipe recipe;
  float knownG = 0;  // chỉ dùng cho CMD_CAL
};
struct TelemetryMsg {
  char json[512];
};
QueueHandle_t cmdQueue = nullptr;
QueueHandle_t telemetryQueue = nullptr;  // chỉ giữ bản tin mới nhất

// ===================== Đối tượng phần cứng =====================
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
HX711 scale;
OneWire oneWire(PIN_DS18B20);
DallasTemperature ds18(&oneWire);
Preferences prefs;
Servo nozzleServo;

// ===================== Biến toàn cục =====================
State state = ST_IDLE;
String lastMessage = "Ready";

float weightG = 0, weightEma = 0, flowGps = 0;
float waterTempC = NAN;
bool pumpOn = false;
int servoAngle = SERVO_MID_DEG;
int servoDir = 1;

uint32_t brewStartMs = 0, stateStartMs = 0;
uint32_t lastProgressMs = 0;
float lastProgressG = 0;
float peakG = 0;               // khối lượng lớn nhất kể từ khi trừ bì, để phát hiện nhấc ly
uint32_t pumpTestUntilMs = 0;  // != 0 khi đang chạy lệnh PUMP để test

// Cân: trừ bì không chặn, trung bình TARE_SAMPLES mẫu
float calFactor = HX711_CAL_FACTOR;
uint32_t calSeq = 0;  // tăng sau mỗi lần chỉnh cân để Dashboard biết có kết quả mới
long scaleOffset = 0, lastRaw = 0;
int tareLeft = 0;
long tareSum = 0;
uint32_t lastScaleMs = 0;
bool scaleSeen = false;
volatile bool mqttOnline = false;

// Bộ đệm vòng để tính lưu lượng = (m(t) - m(t-Δt)) / Δt
float histW[FLOW_WINDOW];
uint32_t histT[FLOW_WINDOW];
uint8_t histCount = 0, histHead = 0;

// Nhấp relay ở những gram cuối: bật một nhịp ngắn, tắt chờ cân ổn định, rồi tính nhịp tiếp theo
bool pulsing = false;
uint32_t pulseMs = 0, pulseEdgeMs = 0;
float pumpFlowGps = PUMP_FLOW_GUESS_GPS;  // lưu lượng đo được khi bơm chạy liên tục
uint32_t pumpOnSinceMs = 0;
uint32_t pumpEdgeMs = 0;  // lần đóng/cắt relay gần nhất
uint32_t tempFails = 0;   // số lần đọc DS18B20 hỏng từ khi khởi động, để đo mức nhiễu

// Mẻ đang pha, giữ trong RAM RTC nên còn nguyên khi watchdog khởi động lại chip (mất điện thì mất).
// Không được có giá trị khởi tạo, nếu không chip sẽ xoá nó lúc khởi động.
struct BrewSave {
  uint32_t magic;
  char name[32];
  float doseG, ratio, bloomG;
  uint32_t bloomS, drawdownS;
  uint32_t state, stateMs, brewMs, resumes;
  int32_t scaleOffset;
  float weightG;
  uint32_t sum;
};
RTC_NOINIT_ATTR BrewSave saved;
#define SAVE_MAGIC 0x50484E31
uint32_t resumes = 0;       // số lần mẻ này đã pha tiếp sau khi treo
uint32_t resumeAtMs = 0;    // != 0: đang chờ cân ổn định để pha tiếp
float resumeWeightG = 0;
int bootReason = 0;

#if SIMULATION_MODE
// Mô hình vật lý đơn giản của bơm: lưu lượng bám theo relay với quán tính bậc nhất
float simMassG = 0, simFlowGps = 0;
uint32_t simLastMs = 0;
#endif

// ===================== Tiện ích =====================
void setPump(bool on) {
  if (on && !pumpOn) pumpOnSinceMs = millis();
  if (on != pumpOn) pumpEdgeMs = millis();
  pumpOn = on;
  digitalWrite(PIN_PUMP, on == (bool)PUMP_RELAY_ACTIVE_HIGH ? HIGH : LOW);
}

void startPump() {
  pulsing = false;
  setPump(true);
}

// Sáng liên tục = bơm chạy, chớp nhanh = lỗi, chớp chậm = pha xong
void updateLed() {
  bool on = pumpOn;
  if (state == ST_ERROR) on = (millis() / 150) % 2;
  else if (state == ST_DONE) on = (millis() / 600) % 2;
  digitalWrite(PIN_LED, on ? HIGH : LOW);
}

bool pumpJustSwitched(uint32_t ms) { return pumpEdgeMs != 0 && millis() - pumpEdgeMs < ms; }

void setState(State s, const char* msg = nullptr) {
  state = s;
  stateStartMs = millis();
  lastProgressMs = millis();
  lastProgressG = weightG;
  pumpTestUntilMs = 0;
  resumeAtMs = 0;
  if (msg) lastMessage = msg;
  Serial.printf("[STATE] %s - %s\n", STATE_NAMES[s], lastMessage.c_str());
}

void resetFlowHistory() {
  histCount = 0;
  histHead = 0;
  flowGps = 0;
}

bool isBrewing() { return state != ST_IDLE && state != ST_DONE && state != ST_ERROR; }

void failBrew(const char* msg) {
  setPump(false);
  setState(ST_ERROR, msg);
}

void abortBrew(const char* msg) {
  setPump(false);
  setState(ST_IDLE, msg);
}

// ===================== Cảm biến =====================
bool scaleOk() { return scaleSeen && millis() - lastScaleMs < SCALE_TIMEOUT_MS; }

// Bắt đầu trừ bì; readWeight() gom mẫu và chốt điểm 0 khi tareLeft về 0
void tareScale() {
#if SIMULATION_MODE
  simMassG = 0;
#else
  tareLeft = TARE_SAMPLES;
  tareSum = 0;
#endif
  weightEma = 0;
  weightG = 0;
  peakG = 0;
}

#if SIMULATION_MODE
void updateSimPlant() {
  uint32_t now = millis();
  float dt = (now - simLastMs) / 1000.0f;
  simLastMs = now;
  if (dt <= 0 || dt > 0.5f) return;
  float target = pumpOn ? SIM_MAX_FLOW_GPS : 0.0f;
  simFlowGps += (target - simFlowGps) * dt / SIM_PUMP_TAU_S;
  simMassG += simFlowGps * dt;
}
#endif

void readWeight() {
#if SIMULATION_MODE
  static uint32_t lastRead = 0;
  updateSimPlant();
  if (millis() - lastRead < 100) return;  // giống tốc độ 10 SPS của HX711
  lastRead = millis();
  float raw = simMassG + SIM_NOISE_G * (random(-100, 101) / 100.0f);
  lastScaleMs = lastRead;
  scaleSeen = true;
#else
  if (pumpJustSwitched(PUMP_QUIET_MS) || !scale.is_ready()) return;
  // scale.read() chờ không giới hạn nếu DT chỉ chớp LOW vì nhiễu, nên phải chắc DT giữ LOW thật rồi mới đọc
  for (int i = 0; i < 3; i++) {
    delayMicroseconds(10);
    if (!scale.is_ready()) return;
  }
  long counts = scale.read();
  if (counts >= 8388607L || counts <= -8388608L) return;  // ADC bão hoà: đứt dây hoặc quá tải
  lastScaleMs = millis();
  scaleSeen = true;
  lastRaw = counts;
  if (tareLeft > 0) {
    tareSum += counts;
    if (--tareLeft == 0) {
      scaleOffset = tareSum / TARE_SAMPLES;
      resetFlowHistory();
    }
    return;
  }
  float raw = (counts - scaleOffset) / calFactor;
#endif
  weightEma = EMA_ALPHA * raw + (1.0f - EMA_ALPHA) * weightEma;
  weightG = weightEma;
  peakG = max(peakG, weightG);
}

void updateFlow() {
  static uint32_t lastSample = 0;
  if (millis() - lastSample < FLOW_SAMPLE_MS) return;
  lastSample = millis();

  histW[histHead] = weightG;
  histT[histHead] = lastSample;
  histHead = (histHead + 1) % FLOW_WINDOW;
  if (histCount < FLOW_WINDOW) histCount++;
  if (histCount < 2) { flowGps = 0; return; }

  uint8_t oldest = (histCount < FLOW_WINDOW) ? 0 : histHead;
  uint8_t newest = (histHead + FLOW_WINDOW - 1) % FLOW_WINDOW;
  float dt = (histT[newest] - histT[oldest]) / 1000.0f;
  if (dt > 0) flowGps = (histW[newest] - histW[oldest]) / dt;
}

void updateTemperature() {
  static uint32_t lastReq = 0;
  static uint32_t lastGood = 0;
  static bool waiting = false;
  if (pumpJustSwitched(PUMP_QUIET_MS)) return;
  if (!waiting && millis() - lastReq > 1000) {
    ds18.requestTemperatures();
    lastReq = millis();
    waiting = true;
  } else if (waiting && millis() - lastReq > 800) {
    float t = ds18.getTempCByIndex(0);
    if (t != DEVICE_DISCONNECTED_C) {
      waterTempC = t;
      lastGood = millis();
    } else {
      tempFails++;
      if (millis() - lastGood > TEMP_HOLD_MS) waterTempC = NAN;  // mất cảm biến thật thì không giữ số cũ
    }
    waiting = false;
  }
}

// ===================== Điều khiển bơm qua relay (chỉ bật/tắt, không PWM) =====================
// Còn xa mục tiêu thì chạy liên tục. Trong SLOWDOWN_ZONE_G cuối thì nhấp từng nhịp, độ dài nhịp tính từ
// lượng nước còn thiếu và lưu lượng vừa đo, nên dừng sát mục tiêu mà relay chỉ đóng cắt vài lần.
void controlPump(float remainingG) {
  uint32_t now = millis();
  if (!pulsing) {
    // cửa sổ đo đã nằm trọn trong lúc bơm chạy -> số đo lưu lượng đáng tin
    if (pumpOn && now - pumpOnSinceMs > (FLOW_WINDOW + 2) * FLOW_SAMPLE_MS && flowGps > 0.3f) pumpFlowGps = flowGps;
    if (remainingG >= SLOWDOWN_ZONE_G) return;
    pulsing = true;
    setPump(false);
    pulseEdgeMs = now;
    return;
  }
  if (pumpOn) {
    if (now - pulseEdgeMs >= pulseMs) {
      setPump(false);
      pulseEdgeMs = now;
    }
  } else if (now - pulseEdgeMs >= PULSE_SETTLE_MS) {
    pulseMs = (uint32_t)constrain(700.0f * remainingG / pumpFlowGps, (float)PULSE_MIN_MS, (float)PULSE_MAX_MS);
    setPump(true);
    pulseEdgeMs = now;
  }
}

// Kiểm tra bơm chạy mà khối lượng không tăng (hết nước / lệch cốc)
bool checkNoFlow() {
  if (weightG - lastProgressG > 0.5f) {
    lastProgressG = weightG;
    lastProgressMs = millis();
  }
  return millis() - lastProgressMs > NO_FLOW_TIMEOUT_MS;
}

// Các lỗi phải ngắt bơm ngay, kiểm tra trước state machine. limitG = mức nước tối đa của giai đoạn hiện tại.
const char* checkPourFault(float limitG) {
  if (!scaleOk()) return "Loi: mat tin hieu can HX711";
  if (weightG > limitG || weightG > MAX_SAFE_WATER_G) return "Loi: qua muc nuoc an toan (chong tran phin)";
  if (weightG < peakG - CUP_LOST_DROP_G) return "Loi: ly/phin bi nhac khoi can";
  return nullptr;
}

// ===================== Servo quét vòi =====================
void sweepServo(bool active) {
  static uint32_t last = 0;
  static bool wasActive = false;
  if (!active) {
    if (wasActive) {  // rót xong thì đưa vòi về giữa phin
      servoAngle = SERVO_MID_DEG;
      nozzleServo.write(servoAngle);
    }
    wasActive = false;
    return;
  }
  wasActive = true;
  if (millis() - last < SERVO_STEP_MS || pumpJustSwitched(SERVO_AFTER_PUMP_MS)) return;
  last = millis();
  servoAngle += servoDir * 2;
  if (servoAngle >= SERVO_MAX_DEG) { servoAngle = SERVO_MAX_DEG; servoDir = -1; }
  if (servoAngle <= SERVO_MIN_DEG) { servoAngle = SERVO_MIN_DEG; servoDir = 1; }
  nozzleServo.write(servoAngle);
}

// ===================== Pha tiếp sau khi chip treo =====================
uint32_t saveSum(const BrewSave& s) {
  uint32_t h = 2166136261u;  // FNV-1a
  const uint8_t* p = (const uint8_t*)&s;
  for (size_t i = 0; i < offsetof(BrewSave, sum); i++) h = (h ^ p[i]) * 16777619u;
  return h;
}

// Gọi mỗi vòng loop. Chỉ mẻ đã qua bước trừ bì mới pha tiếp được.
void saveBrew() {
  if (resumeAtMs != 0) return;  // giữ nguyên bản lưu cho đến khi kiểm tra xong số cân
  if (!isBrewing() || state == ST_TARING) { saved.magic = 0; return; }
  BrewSave s;
  memset(&s, 0, sizeof(s));
  s.magic = SAVE_MAGIC;
  strlcpy(s.name, recipe.name, sizeof(s.name));
  s.doseG = recipe.doseG;
  s.ratio = recipe.ratio;
  s.bloomG = recipe.bloomG;
  s.bloomS = recipe.bloomS;
  s.drawdownS = recipe.drawdownS;
  s.state = state;
  s.stateMs = millis() - stateStartMs;
  s.brewMs = millis() - brewStartMs;
  s.resumes = resumes;
  s.scaleOffset = scaleOffset;
  s.weightG = weightG;
  s.sum = saveSum(s);
  saved = s;
}

// Lúc khởi động: nạp lại mẻ dở. Bơm vẫn tắt cho đến khi checkResume() xác nhận số cân.
void restoreBrew() {
  BrewSave s = saved;
  saved.magic = 0;
  if (s.magic != SAVE_MAGIC || s.sum != saveSum(s)) return;
  if (s.state < ST_BLOOM_POUR || s.state > ST_DRAWDOWN) return;
  if (s.resumes >= RESUME_MAX) {
    failBrew("Loi: chip treo qua nhieu lan trong mot me, kiem tra day bom");
    return;
  }
  strlcpy(recipe.name, s.name, sizeof(recipe.name));
  recipe.doseG = s.doseG;
  recipe.ratio = s.ratio;
  recipe.bloomG = s.bloomG;
  recipe.bloomS = s.bloomS;
  recipe.drawdownS = s.drawdownS;
  resumes = s.resumes + 1;
  s.resumes = resumes;  // treo tiếp ngay lúc khởi động thì vẫn được đếm
  s.sum = saveSum(s);
  saved = s;
  setState((State)s.state, "Chip vua bi treo, dang kiem tra can de pha tiep");
  stateStartMs = millis() - s.stateMs;
  brewStartMs = millis() - s.brewMs;
  tareLeft = 0;  // giữ điểm 0 cũ, trừ bì lại sẽ mất số nước đã rót
  scaleOffset = s.scaleOffset;
  resumeWeightG = weightEma = weightG = peakG = s.weightG;
  resumeAtMs = millis() + RESUME_SETTLE_MS;
}

// Trả về true khi còn phải chờ (bơm tắt)
bool checkResume() {
  if (resumeAtMs == 0) return false;
  setPump(false);
  if ((int32_t)(resumeAtMs - millis()) > 0) return true;
  resumeAtMs = 0;
  if (state != ST_DRAWDOWN) {
    if (!scaleOk()) { failBrew("Loi: chip treo, khong pha tiep vi mat tin hieu can"); return false; }
    if (weightG < resumeWeightG - RESUME_DROP_G || weightG > resumeWeightG + RESUME_GAIN_G) {
      failBrew("Loi: chip treo, khong pha tiep vi so can da thay doi");
      return false;
    }
  }
  peakG = weightG;
  resetFlowHistory();
  lastProgressG = weightG;
  lastProgressMs = millis();
  lastMessage = "Da pha tiep sau khi chip treo (lan " + String(resumes) + ")";
  Serial.printf("[RESUME] %s\n", lastMessage.c_str());
  if (state == ST_BLOOM_POUR || state == ST_POURING) startPump();
  return false;
}

// ===================== State machine =====================
// Trả về false (và giữ nguyên mẻ đang pha) nếu không thể bắt đầu
bool startBrew(const Recipe& r) {
  if (isBrewing()) {
    Serial.println("[START] Dang pha, bo qua lenh START");
    return false;
  }
  const char* err = nullptr;
  if (!(r.doseG > 0) || !(r.ratio > 0) || !(r.bloomG > 0) || r.bloomG >= r.targetG() || r.bloomS > 600 || r.drawdownS > 3600) {
    err = "Cong thuc khong hop le";
  } else if (r.targetG() > MAX_SAFE_WATER_G) {
    err = "Cong thuc vuot muc nuoc an toan cua phin nho";
  } else if (!scaleOk()) {
    err = "Khong the pha: can HX711 khong phan hoi";
  }
#if REQUIRE_TEMP_OK
  else if (!(waterTempC >= TEMP_MIN_C && waterTempC <= TEMP_MAX_C)) {
    err = "Khong the pha: nuoc chua dat nhiet do";
  }
#endif
  if (err) {
    lastMessage = err;
    Serial.printf("[START] %s\n", err);
    return false;
  }
  recipe = r;
  resumes = 0;
  setPump(false);
  tareScale();
  resetFlowHistory();
  brewStartMs = millis();
  setState(ST_TARING, "Auto-tare");
  return true;
}

void runStateMachine() {
  const float target = recipe.targetG();
  if (checkResume()) { updateLed(); return; }
  if (state == ST_BLOOM_POUR || state == ST_BLOOM_REST || state == ST_POURING) {
    const char* fault = checkPourFault((state == ST_POURING ? target : recipe.bloomG) + OVERSHOOT_LIMIT_G);
    if (fault) { failBrew(fault); sweepServo(false); updateLed(); return; }
  }
  switch (state) {
    case ST_IDLE:
    case ST_DONE:
    case ST_ERROR:
      if (pumpTestUntilMs != 0 && (int32_t)(pumpTestUntilMs - millis()) > 0) break;
      pumpTestUntilMs = 0;
      setPump(false);
      break;

    case ST_TARING:
      if (tareLeft > 0 && millis() - stateStartMs > TARE_TIMEOUT_MS) { failBrew("Loi: can khong tru bi duoc"); break; }
      if (tareLeft == 0 && millis() - stateStartMs > 800) {
        resetFlowHistory();
        startPump();
        setState(ST_BLOOM_POUR, "Stage 1: Bloom - bom nuoc u");
      }
      break;

    case ST_BLOOM_POUR:
      controlPump(recipe.bloomG - weightG);
      if (checkNoFlow()) { failBrew("Loi: khong co dong chay"); break; }
      if (weightG >= recipe.bloomG - STOP_OFFSET_G) {
        setPump(false);
        setState(ST_BLOOM_REST, "Stage 1: Bloom - nghi thoat CO2");
      }
      break;

    case ST_BLOOM_REST: {
#if SIMULATION_MODE
      uint32_t bloomMs = min(recipe.bloomS, (uint32_t)10) * 1000UL;
#else
      uint32_t bloomMs = recipe.bloomS * 1000UL;
#endif
      uint32_t elapsed = millis() - stateStartMs;
      if (elapsed >= bloomMs) {
        startPump();
        setState(ST_POURING, "Stage 2: Rot nuoc chinh");
      } else {
        uint32_t remS = (bloomMs - elapsed + 999) / 1000;
        lastMessage = "Stage 1: U ca phe (con " + String(remS) + "s)";
      }
      break;
    }

    case ST_POURING:
      controlPump(target - weightG);
      if (checkNoFlow()) { failBrew("Loi: khong co dong chay"); break; }
      if (weightG >= target - STOP_OFFSET_G) {
        setPump(false);
        setState(ST_DRAWDOWN, "Stage 3: Cho ca phe nho giot");
      }
      break;

    case ST_DRAWDOWN: {
      // Cách A (Ly + Phin đặt chung trên bàn cân): theo định luật bảo toàn khối lượng,
      // nước chảy từ phin xuống ly không làm đổi tổng khối lượng hệ -> đếm ngược thời gian nhỏ giọt.
#if SIMULATION_MODE
      uint32_t drawdownMs = min(recipe.drawdownS, (uint32_t)10) * 1000UL;
#else
      uint32_t drawdownMs = recipe.drawdownS * 1000UL;
#endif
      uint32_t elapsed = millis() - stateStartMs;
      if (elapsed >= drawdownMs) {
        setState(ST_DONE, "Hoan tat! Ly ca phe phin da san sang");
      } else {
        uint32_t remS = (drawdownMs - elapsed + 999) / 1000;
        lastMessage = "Stage 3: Nho giot (con " + String(remS) + "s)";
      }
      break;
    }
  }
  sweepServo(state == ST_BLOOM_POUR || state == ST_POURING);
  updateLed();
}

// ===================== Mạng (chạy trong netTask) =====================
void onMqtt(char* topic, byte* payload, unsigned int len) {
  JsonDocument doc;
  if (deserializeJson(doc, payload, len)) { Serial.println("[MQTT] JSON loi"); return; }
  const char* action = doc["action"] | "";
  Serial.printf("[MQTT] action=%s\n", action);

  Command cmd;
  if (strcmp(action, "START_BREW") == 0) {
    cmd.type = CMD_START;
    strlcpy(cmd.recipe.name, doc["recipe_name"] | "Phin_Custom", sizeof(cmd.recipe.name));
    cmd.recipe.doseG     = doc["coffee_dose_g"] | 22.0f;
    cmd.recipe.ratio     = doc["ratio"] | 4.0f;
    cmd.recipe.bloomG    = doc["bloom_water_g"] | 28.0f;
    cmd.recipe.bloomS    = doc["bloom_time_s"] | 40;
    cmd.recipe.drawdownS = doc["drawdown_time_s"] | DRAWDOWN_DEFAULT_S;
  } else if (strcmp(action, "STOP") == 0) {
    cmd.type = CMD_STOP;
    xQueueReset(cmdQueue);  // STOP huỷ mọi lệnh còn chờ
  } else if (strcmp(action, "TARE") == 0) {
    cmd.type = CMD_TARE;
  } else if (strcmp(action, "CALIBRATE") == 0) {
    cmd.type = CMD_CAL;
    cmd.knownG = doc["known_g"] | 0.0f;
  } else if (strcmp(action, "CAL_RESET") == 0) {
    cmd.type = CMD_CAL_RESET;
  } else {
    return;
  }
  xQueueSend(cmdQueue, &cmd, 0);
}

void beginWifi() {
  if (strcmp(WIFI_SSID, "Wokwi-GUEST") == 0) {
    // Kênh 6 là kênh AP ảo của Wokwi -> bỏ qua quét 13 kênh, kết nối tức thì
    WiFi.begin(WIFI_SSID, WIFI_PASS, 6);
  } else {
    WiFi.begin(WIFI_SSID, WIFI_PASS);
#if defined(CONFIG_IDF_TARGET_ESP32C3) && !SIMULATION_MODE
    // Anten gốm trên ESP32-C3-Zero bắt Wi-Fi ổn định hơn ở công suất phát 8.5 dBm (tránh sụt nguồn)
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
#endif
  }
}

void ensureWifi() {
  static bool wasConnected = false;
  static bool started = false;
  static uint32_t lastTry = 0;
  if (WiFi.status() == WL_CONNECTED) {
    if (!wasConnected) {
      wasConnected = true;
      Serial.printf("[WiFi] Da ket noi! IP: %s\n", WiFi.localIP().toString().c_str());
    }
    return;
  }
  wasConnected = false;
  if (started && millis() - lastTry < 15000) return;
  started = true;
  lastTry = millis();
  Serial.printf("[WiFi] Dang ket noi %s...\n", WIFI_SSID);
  beginWifi();
}

void ensureMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;
  static bool started = false;
  static uint32_t lastTry = 0;
  if (started && millis() - lastTry < 3000) return;
  started = true;
  String cid = "phy3640-coffee-" + String((uint32_t)ESP.getEfuseMac(), HEX) + "-" + String(random(1000, 9999));
  Serial.printf("[MQTT] Dang ket noi %s:%d ...\n", MQTT_HOST, MQTT_PORT);
  const char* user = strlen(MQTT_USER) ? MQTT_USER : nullptr;
  const char* pass = strlen(MQTT_USER) ? MQTT_PASS : nullptr;
  if (mqtt.connect(cid.c_str(), user, pass, TOPIC_STATUS, 0, true, "offline")) {
    mqtt.subscribe(TOPIC_COMMAND);
    mqtt.publish(TOPIC_STATUS, "online", true);
    Serial.println("[MQTT] Da ket noi broker thanh cong! San sang nhan lenh tu Node-RED.");
  } else {
    Serial.printf("[MQTT] Ket noi that bai (rc=%d), thu lai sau 3s\n", mqtt.state());
  }
  lastTry = millis();
}

void netTask(void*) {
  static TelemetryMsg msg;
  WiFi.mode(WIFI_STA);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMqtt);
  mqtt.setBufferSize(640);
  for (;;) {
    ensureWifi();
    ensureMqtt();
    mqtt.loop();
    mqttOnline = mqtt.connected();
    if (xQueueReceive(telemetryQueue, &msg, 0) == pdTRUE && mqttOnline) mqtt.publish(TOPIC_TELEMETRY, msg.json);
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ===================== Hiệu chuẩn cân (Serial và Dashboard dùng chung) =====================
void calResult(const String& msg) {
  calSeq++;
  lastMessage = msg;
  Serial.printf("[CAL] %s\n", msg.c_str());
}

// Tính hệ số từ vật chuẩn đang đặt trên cân (đã TARE khi cân trống) và lưu vào flash
void calibrate(float knownG) {
#if SIMULATION_MODE
  calResult("Chinh can: khong dung trong che do mo phong");
#else
  if (!scaleOk() || tareLeft > 0) { calResult("Chinh can: can chua san sang"); return; }
  if (!(knownG >= CAL_MIN_G && knownG <= CAL_MAX_G)) { calResult("Chinh can: vat chuan phai tu 20 den 5000 g"); return; }
  if (fabsf(flowGps) > 0.5f) { calResult("Chinh can: so can chua dung yen, cho vai giay roi thu lai"); return; }
  // weightG đã qua bộ lọc nên ít nhiễu hơn một mẫu thô
  float factor = weightG * calFactor / knownG;
  if (!(factor > HX711_CAL_FACTOR * 0.5f && factor < HX711_CAL_FACTOR * 2.0f)) {
    calResult("Chinh can: ket qua vo ly, kiem tra TARE va so gam da nhap");
    return;
  }
  calFactor = factor;
  prefs.putFloat("cal", calFactor);
  weightEma = weightG = knownG;
  peakG = knownG;
  resetFlowHistory();
  char msg[64];
  snprintf(msg, sizeof(msg), "Chinh can: da luu he so %.2f", calFactor);
  calResult(msg);
#endif
}

void resetCalibration() {
  prefs.remove("cal");
  weightEma = weightG = weightG * calFactor / HX711_CAL_FACTOR;
  peakG = weightG;
  resetFlowHistory();
  calFactor = HX711_CAL_FACTOR;
  char msg[64];
  snprintf(msg, sizeof(msg), "Chinh can: ve he so mac dinh %.2f", calFactor);
  calResult(msg);
}

// ===================== Lệnh & telemetry (chạy trong loop) =====================
void handleCommands() {
  Command cmd;
  while (xQueueReceive(cmdQueue, &cmd, 0) == pdTRUE) {
    if (cmd.type == CMD_STOP) {
      abortBrew("Da dung boi nguoi dung");
    } else if (cmd.type == CMD_START) {
      startBrew(cmd.recipe);
    } else if (cmd.type == CMD_TARE && !isBrewing()) {
      tareScale();
      lastMessage = "Tare";
    } else if (cmd.type == CMD_CAL && !isBrewing()) {
      calibrate(cmd.knownG);
    } else if (cmd.type == CMD_CAL_RESET && !isBrewing()) {
      resetCalibration();
    }
  }
}

void publishTelemetry() {
  static uint32_t last = 0;
  if (millis() - last < TELEMETRY_PERIOD_MS) return;
  last = millis();

  bool running = isBrewing();
  static uint32_t lastSerialLog = 0;
  if (running && millis() - lastSerialLog >= 1000) {
    lastSerialLog = millis();
    Serial.printf("[BREW] %s | %.1f / %.0f g | flow=%.2f g/s | temp=%.1f C | bom=%s\n",
                  STATE_NAMES[state], weightG, recipe.targetG(), max(flowGps, 0.0f), waterTempC, pumpOn ? "BAT" : "TAT");
  }

  if (!mqttOnline) return;

  JsonDocument doc;
  doc["state"] = STATE_NAMES[state];
  doc["recipe"] = recipe.name;
  doc["weight_g"] = roundf(weightG * 10) / 10;
  doc["target_g"] = recipe.targetG();
  doc["flow_rate_gps"] = roundf(max(flowGps, 0.0f) * 10) / 10;
  if (!isnan(waterTempC)) {
    doc["water_temp_c"] = roundf(waterTempC * 10) / 10;
    doc["temp_ok"] = waterTempC >= TEMP_MIN_C && waterTempC <= TEMP_MAX_C;
  }
  doc["elapsed_s"] = running ? (millis() - brewStartMs) / 1000 : 0;
  doc["servo_angle"] = servoAngle;
  doc["scale_ok"] = scaleOk();
  doc["cal_factor"] = roundf(calFactor * 100) / 100;
  doc["cal_seq"] = calSeq;
  doc["pump_on"] = pumpOn;
  doc["boot"] = bootReason;
  doc["resumes"] = resumes;
  doc["temp_fails"] = tempFails;
  doc["message"] = lastMessage;

  static TelemetryMsg msg;
  serializeJson(doc, msg.json, sizeof(msg.json));
  xQueueOverwrite(telemetryQueue, &msg);
}

// ===================== Nút nhấn & Serial =====================
// Trả về true đúng một lần cho mỗi lần nhấn, sau khi chân giữ LOW ít nhất 30 ms (lọc nhiễu từ motor bơm)
struct Button {
  uint8_t pin;
  uint32_t lowSince;
  bool low, fired;
};
Button btnStop = {PIN_BTN_STOP, 0, false, false};
Button btnTare = {PIN_BTN_TARE, 0, false, false};

bool pressed(Button& b) {
  if (digitalRead(b.pin) != LOW) {
    b.low = b.fired = false;
    return false;
  }
  if (!b.low) {
    b.low = true;
    b.lowSince = millis();
  }
  if (b.fired || millis() - b.lowSince < 30) return false;
  b.fired = true;
  return true;
}

void handleButtons() {
  if (pressed(btnStop)) abortBrew("Dung khan cap (nut nhan)");
  if (pressed(btnTare) && !isBrewing()) {
    tareScale();
    lastMessage = "Tare";
    Serial.println("[BTN] Tare");
  }
}

void printStatus() {
  Serial.printf("[STATUS] %s - %s\n", STATE_NAMES[state], lastMessage.c_str());
  Serial.printf("  Can: %s | %.1f g | raw=%ld | offset=%ld | he so=%.4f\n",
                scaleOk() ? "OK" : "KHONG PHAN HOI", weightG, lastRaw, scaleOffset, calFactor);
  if (isnan(waterTempC)) Serial.println("  Nhiet do: KHONG THAY DS18B20");
  else Serial.printf("  Nhiet do: %.1f C\n", waterTempC);
  Serial.printf("  WiFi: %s | MQTT: %s\n", WiFi.status() == WL_CONNECTED ? "OK" : "chua ket noi", mqttOnline ? "OK" : "chua ket noi");
}

void printHelp() {
  Serial.println("[HELP] STATUS | START | STOP | TARE");
  Serial.println("  CAL <gam>          hieu chuan can bang vat chuan (TARE truoc)");
  Serial.println("  CAL RESET          ve he so mac dinh trong config.h");
  Serial.println("  PUMP <giay>        bat relay bom, mac dinh 2, toi da 10 giay");
  Serial.println("  SERVO <do>         quay thu servo, 0-180");
  Serial.println("  HANG               gia lap chip treo de thu pha tiep");
}

void runSerialCommand(char* line) {
  for (char* p = line; *p; p++) *p = toupper(*p);
  char* cmd = strtok(line, " \t");
  if (!cmd) return;
  char* a1 = strtok(nullptr, " \t");

  if (strcmp(cmd, "STOP") == 0) { abortBrew("Da dung qua Serial"); return; }
  if (strcmp(cmd, "STATUS") == 0) { printStatus(); return; }
  if (strcmp(cmd, "HELP") == 0) { printHelp(); return; }
  if (strcmp(cmd, "HANG") == 0) {  // giả lập chip treo giữa mẻ để thử watchdog và pha tiếp
    Serial.println("[TEST] Treo chip, watchdog se khoi dong lai");
    setPump(false);
    while (true) {}
  }
  // Các lệnh còn lại không được chen vào mẻ đang pha
  if (isBrewing()) { Serial.println("[SERIAL] Dang pha, chi nhan STOP, STATUS, HANG"); return; }

  if (strcmp(cmd, "START") == 0) {
    startBrew(recipe);
  } else if (strcmp(cmd, "TARE") == 0) {
    tareScale();
    Serial.println("[SERIAL] Tare");
  } else if (strcmp(cmd, "CAL") == 0) {
    if (a1 && strcmp(a1, "RESET") == 0) {
      resetCalibration();
    } else {
      calibrate(a1 ? atof(a1) : 0);
    }
  } else if (strcmp(cmd, "PUMP") == 0) {
    int seconds = a1 ? constrain(atoi(a1), 1, 10) : 2;
    pumpTestUntilMs = millis() + seconds * 1000UL;
    if (pumpTestUntilMs == 0) pumpTestUntilMs = 1;
    setPump(true);
    Serial.printf("[TEST] Bat relay bom %d giay (STOP de dung)\n", seconds);
  } else if (strcmp(cmd, "SERVO") == 0) {
    servoAngle = a1 ? constrain(atoi(a1), 0, 180) : SERVO_MID_DEG;
    nozzleServo.write(servoAngle);
    Serial.printf("[TEST] Servo %d do\n", servoAngle);
  } else {
    printHelp();
  }
}

void handleSerial() {
  static char line[64];
  static size_t len = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      line[len] = 0;
      len = 0;
      runSerialCommand(line);
    } else if (len < sizeof(line) - 1) {
      line[len++] = c;
    }
  }
}

// ===================== setup / loop =====================
void setup() {
  // Relay phải ở mức TẮT trước mọi việc khác
  digitalWrite(PIN_PUMP, PUMP_RELAY_ACTIVE_HIGH ? LOW : HIGH);
  pinMode(PIN_PUMP, OUTPUT);
  setPump(false);

#if ARDUINO_USB_CDC_ON_BOOT
  // Không có máy tính đọc cổng USB thì bỏ log, không để Serial làm chậm vòng điều khiển bơm
  Serial.setTxBufferSize(2048);
  Serial.begin(115200);
  // KHÔNG đặt 0: core 2.0.17 đếm lùi từ giá trị này, 0 thành vòng lặp vô tận khi bộ đệm đầy mà
  // cổng USB vẫn cắm nhưng không ai đọc (đã mở rồi đóng Serial Monitor), làm watchdog khởi động lại giữa mẻ.
  Serial.setTxTimeoutMs(5);
#else
  Serial.begin(115200);
#endif
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BTN_TARE, INPUT_PULLUP);
  pinMode(PIN_BTN_STOP, INPUT_PULLUP);

  ESP32PWM::allocateTimer(0);
  nozzleServo.setPeriodHertz(50);
  nozzleServo.attach(PIN_SERVO, 500, 2400);
  nozzleServo.write(servoAngle);

  scale.begin(PIN_HX711_DT, PIN_HX711_SCK);
#if !SIMULATION_MODE
  pinMode(PIN_HX711_DT, INPUT_PULLUP);  // chưa cắm HX711 thì DT luôn HIGH = "chưa sẵn sàng", không đọc số rác
#endif
  prefs.begin("coffee", false);
  calFactor = prefs.getFloat("cal", HX711_CAL_FACTOR);
  tareScale();
#if SIMULATION_MODE
  simLastMs = millis();
  Serial.println("[SIM] SIMULATION_MODE = 1: khoi luong nuoc duoc mo phong theo duty bom");
#endif

  ds18.begin();
  ds18.setWaitForConversion(false);

  cmdQueue = xQueueCreate(4, sizeof(Command));
  telemetryQueue = xQueueCreate(1, sizeof(TelemetryMsg));
  xTaskCreate(netTask, "net", 8192, nullptr, 1, nullptr);

  // Mô-tơ bơm từng gây nhiễu làm treo chip giữa lúc đang bơm. Khi đó watchdog khởi động lại và bơm tắt.
  esp_reset_reason_t why = esp_reset_reason();
  if (why == ESP_RST_TASK_WDT || why == ESP_RST_INT_WDT || why == ESP_RST_WDT) lastMessage = "Chip vua bi treo va tu khoi dong lai (nhieu tu bom?)";
  else if (why == ESP_RST_BROWNOUT) lastMessage = "Chip vua khoi dong lai do sut ap nguon";
  else if (why == ESP_RST_PANIC) lastMessage = "Chip vua khoi dong lai do loi phan mem";
  bootReason = (int)why;
  Serial.printf("[BOOT] reset_reason=%d - %s\n", (int)why, lastMessage.c_str());
  if (why == ESP_RST_TASK_WDT || why == ESP_RST_INT_WDT || why == ESP_RST_WDT || why == ESP_RST_PANIC || why == ESP_RST_BROWNOUT) restoreBrew();
  else saved.magic = 0;  // cấp điện lại hoặc bấm reset: người dùng muốn bắt đầu lại

  Serial.println("PHY3640 IoT Gravimetric Coffee Brewer (ESP32-C3-Zero) - ready");
  Serial.println("-> Bam START tren Node-RED Dashboard (hoac go START vao Serial Monitor) de pha!");
  Serial.println("-> Go HELP de xem cac lenh test tung bo phan.");
#if ESP_ARDUINO_VERSION_MAJOR < 3
  esp_task_wdt_init(WATCHDOG_S, true);  // mặc định 5 s là quá lâu khi relay đang đóng
#endif
  enableLoopWDT();
}

void loop() {
  readWeight();
  updateFlow();
  updateTemperature();
  handleCommands();
  handleSerial();
  handleButtons();  // đọc sau cùng để nút STOP thắng mọi lệnh khác
  runStateMachine();
  saveBrew();
  publishTelemetry();
  delay(10);  // nhường CPU cho Wi-Fi/TCP stack & giúp Wokwi mô phỏng đạt ~100% tốc độ
}
