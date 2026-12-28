// Chạy nguyên src/main.cpp trên máy tính với cân, bơm và đồng hồ giả lập.
//   pio pkg install -e esp32-c3-zero        (một lần, để có ArduinoJson)
//   g++ -std=c++17 -Itest/host/stubs -Iinclude -I.pio/libdeps/esp32-c3-zero/ArduinoJson/src test/host/test_brew.cpp -o test_brew
//   ./test_brew
// Thêm -DSIMULATION_MODE=1 để thử bản Wokwi.
#include "../../src/main.cpp"

uint32_t g_ms = 1;
int g_pin[32];
HostSerial Serial;
HostEsp ESP;
HostWiFi WiFi;
float g_waterC = 91.5f;
esp_reset_reason_t g_resetReason = ESP_RST_POWERON;

// ---- Mô hình vật lý: relay -> bơm có quán tính -> nước rơi trễ 200 ms -> cân 10 SPS có nhiễu ----
float plantMaxFlow, plantFlow, waterG, extraG;
bool hxConnected, tankEmpty;
uint32_t hxLast, relayCloses;
std::deque<float> falling;
const long RAW_ZERO = 630770;

void hostTick(uint32_t ms) {
  static int prev = 0;
  if (g_pin[PIN_PUMP] && !prev) relayCloses++;
  prev = g_pin[PIN_PUMP];
  for (uint32_t i = 0; i < ms; i++) {
    g_ms++;
    float want = (g_pin[PIN_PUMP] && !tankEmpty) ? plantMaxFlow : 0;
    plantFlow += (want - plantFlow) * 0.001f / 0.15f;
    falling.push_back(plantFlow * 0.001f);
    if (falling.size() > 200) { waterG += falling.front(); falling.pop_front(); }
  }
}
bool hxGlitch;            // nhiễu kéo DT xuống LOW chớp nhoáng
uint32_t blockedReads;    // số lần read() bị gọi khi HX711 chưa sẵn sàng (trên chip thật sẽ đứng chờ)
bool hxReady() { return hxConnected && g_ms - hxLast >= 100; }
bool HX711::is_ready() { return hxReady() || (hxGlitch && rand() % 10 == 0); }
long HX711::read() {
  if (!hxReady()) blockedReads++;
  hxLast = g_ms;
  return RAW_ZERO + (long)((waterG + extraG + 0.25f * (rand() % 201 - 100) / 100.0f) * 377.05f);
}

int failures = 0;
#define CHECK(c) do { if (!(c)) { failures++; printf("  FAIL dòng %d: %s (state=%s, weight=%.1f, msg=%s)\n", __LINE__, #c, STATE_NAMES[state], weightG, lastMessage.c_str()); } } while (0)

void run(uint32_t ms) { uint32_t end = g_ms + ms; while ((int32_t)(end - g_ms) > 0) loop(); }
bool runUntil(State s, uint32_t maxMs) {
  uint32_t end = g_ms + maxMs;
  while (state != s && (int32_t)(end - g_ms) > 0) loop();
  return state == s;
}
void serial(const char* c) { Serial.in += c; Serial.in += '\n'; run(20); }
void mqttCmd(const char* json) { std::string s = json; onMqtt(nullptr, (byte*)&s[0], s.size()); run(20); }
void press(int pin, uint32_t ms = 100) { g_pin[pin] = LOW; run(ms); g_pin[pin] = HIGH; run(20); }
void reset(float flow = 3.0f) {
  if (state != ST_IDLE) { abortBrew("reset"); }
  plantMaxFlow = flow; plantFlow = waterG = 0; extraG = 350; falling.clear();
  hxConnected = true; tankEmpty = false; g_waterC = 91.5f;
  run(1500); relayCloses = 0; Serial.out.clear();
}
// Chip treo hangMs với relay giữ nguyên, rồi khởi động lại: biến thường về mặc định, chỉ `saved` còn
void crash(esp_reset_reason_t why, uint32_t hangMs = 2000) {
  hostTick(hangMs);
  g_pin[PIN_PUMP] = LOW;
  hostTick(500);
  state = ST_IDLE; recipe = Recipe(); pumpOn = pulsing = scaleSeen = false; lastMessage = "Ready";
  weightG = weightEma = peakG = flowGps = 0; scaleOffset = 0; tareLeft = 0;
  stateStartMs = brewStartMs = lastProgressMs = resumes = resumeAtMs = pumpEdgeMs = 0;
  resetFlowHistory();
  g_resetReason = why;
  setup();
  g_resetReason = ESP_RST_POWERON;
}
const char* START88 = R"({"action":"START_BREW","recipe_name":"Phin_Sua_Da","coffee_dose_g":22,"ratio":4,"bloom_water_g":28,"bloom_time_s":40,"drawdown_time_s":240})";
const char* START108 = R"({"action":"START_BREW","recipe_name":"Phin_Den_Nong","coffee_dose_g":18,"ratio":6,"bloom_water_g":25,"bloom_time_s":40,"drawdown_time_s":270})";
bool pumpPin() { return g_pin[PIN_PUMP] == HIGH; }

#if SIMULATION_MODE
void tests() {
  printf("Bản mô phỏng Wokwi pha trọn một mẻ\n");
  reset(); mqttCmd(START88);
  CHECK(runUntil(ST_DONE, 200000)); CHECK(!pumpPin()); CHECK(fabsf(simMassG - 88) < 3);
  printf("  nước = %.1f g\n", simMassG);
}
#else
void tests() {
  for (float flow : {1.0f, 2.0f, 3.0f, 5.0f, 8.0f}) {
    reset(flow); printf("Pha trọn mẻ 88 g, bơm %.0f g/s\n", flow);
    mqttCmd(START88);
    CHECK(runUntil(ST_BLOOM_REST, 90000)); run(1500); float bloom = waterG;
    CHECK(runUntil(ST_DRAWDOWN, 250000)); run(1500);
    printf("  ủ = %.1f/28 g, tổng = %.1f/88 g, relay đóng %u lần\n", bloom, waterG, relayCloses);
    CHECK(fabsf(bloom - 28) < 3); CHECK(fabsf(waterG - 88) < 3); CHECK(relayCloses <= 30);
    CHECK(runUntil(ST_DONE, 250000)); CHECK(!pumpPin());
  }
  printf("START khi đang pha không đổi công thức\n");
  reset(); mqttCmd(START88); runUntil(ST_POURING, 120000);
  mqttCmd(START108); CHECK(state == ST_POURING); CHECK(fabsf(recipe.targetG() - 88) < 0.01f);
  mqttCmd(R"({"action":"CALIBRATE","known_g":200})"); mqttCmd(R"({"action":"CAL_RESET"})"); CHECK(calSeq == 0);
  serial("TARE"); serial("CAL 200"); serial("PUMP 5"); CHECK(weightG > 20); CHECK(state == ST_POURING);
  mqttCmd(R"({"action":"TARE"})"); CHECK(weightG > 20);

  printf("STOP qua nút, MQTT, Serial\n");
  press(PIN_BTN_STOP); CHECK(state == ST_IDLE); CHECK(!pumpPin());
  reset(); mqttCmd(START88); run(4000); CHECK(pumpPin()); mqttCmd(R"({"action":"STOP"})"); CHECK(!pumpPin()); CHECK(state == ST_IDLE);
  reset(); serial("START"); run(4000); CHECK(pumpPin()); serial("STOP"); CHECK(!pumpPin());

  printf("Hết nước, mất cân, nhấc ly, đặt vật nặng\n");
  reset(); tankEmpty = true; mqttCmd(START88); CHECK(runUntil(ST_ERROR, 25000)); CHECK(!pumpPin());
  reset(); mqttCmd(START88); run(5000); CHECK(pumpPin()); hxConnected = false; run(1100); CHECK(state == ST_ERROR); CHECK(!pumpPin());
  mqttCmd(START88); CHECK(state == ST_ERROR);  // cân chưa trở lại thì không cho pha
  reset(); mqttCmd(START88); run(6000); CHECK(pumpPin()); extraG = 0; run(800); CHECK(state == ST_ERROR); CHECK(!pumpPin());
  reset(); mqttCmd(START88); runUntil(ST_BLOOM_REST, 60000); extraG = 0; run(800); CHECK(state == ST_ERROR);
  reset(); mqttCmd(START88); run(4000); extraG += 200; run(800); CHECK(state == ST_ERROR); CHECK(!pumpPin());
  reset(); mqttCmd(START88); hxConnected = false; CHECK(runUntil(ST_ERROR, 5000));

  printf("Công thức sai bị từ chối\n");
  reset();
  for (const char* bad : {R"({"action":"START_BREW","coffee_dose_g":50,"ratio":10})", R"({"action":"START_BREW","coffee_dose_g":-5})",
                          R"({"action":"START_BREW","bloom_water_g":-1})", R"({"action":"START_BREW","bloom_water_g":200})",
                          R"({"action":"START_BREW","bloom_time_s":5000})", "{", R"({"action":5})"}) {
    mqttCmd(bad); CHECK(state == ST_IDLE); CHECK(!pumpPin());
  }

  printf("Trừ bì, hiệu chuẩn, thử bơm\n");
  reset(); press(PIN_BTN_TARE); run(3000); CHECK(fabsf(weightG) < 0.6f);
  calFactor = 300; extraG += 205.3f; run(5000); serial("CAL 205.3"); CHECK(fabsf(calFactor - 377.05f) < 2); CHECK(prefs.kv.count("cal"));
  float good = calFactor; serial("CAL"); serial("CAL 5"); CHECK(calFactor == good);
  serial("CAL RESET"); CHECK(calFactor == HX711_CAL_FACTOR);
  // Chỉnh cân từ Dashboard
  extraG = 350; run(4000); mqttCmd(R"({"action":"TARE"})"); run(3000); calFactor = 300; extraG += 200; uint32_t seq = calSeq;
  mqttCmd(R"({"action":"CALIBRATE","known_g":200})"); CHECK(calSeq == seq + 1); CHECK(calFactor == 300);  // vừa đặt vật, số chưa đứng yên
  run(5000); mqttCmd(R"({"action":"CALIBRATE","known_g":200})"); CHECK(fabsf(calFactor - 377.05f) < 2); CHECK(fabsf(weightG - 200) < 1);
  good = calFactor;
  for (const char* bad : {R"({"action":"CALIBRATE"})", R"({"action":"CALIBRATE","known_g":-200})", R"({"action":"CALIBRATE","known_g":2000})", R"({"action":"CALIBRATE","known_g":"abc"})"}) {
    mqttCmd(bad); CHECK(calFactor == good);
  }
  run(3000); mqttCmd(R"({"action":"CAL_RESET"})"); CHECK(calFactor == HX711_CAL_FACTOR); CHECK(!prefs.kv.count("cal")); CHECK(fabsf(weightG - 200) < 2);
  publishTelemetry(); mqttOnline = true; run(300); TelemetryMsg tm; CHECK(xQueueReceive(telemetryQueue, &tm, 0)); CHECK(tm.json[strlen(tm.json) - 1] == '}'); mqttOnline = false;
  serial("PUMP 2"); CHECK(pumpPin()); run(1500); CHECK(pumpPin()); run(700); CHECK(!pumpPin());
  serial("PUMP 99"); run(9000); CHECK(pumpPin()); run(1200); CHECK(!pumpPin());
  serial("PUMP 5"); press(PIN_BTN_STOP); CHECK(!pumpPin());
  serial("PUMP 10"); serial("START"); CHECK(state == ST_TARING); CHECK(!pumpPin());

  printf("Chip treo giữa mẻ thì pha tiếp\n");
  for (State at : {ST_BLOOM_POUR, ST_BLOOM_REST, ST_POURING}) for (uint32_t extra : {300u, 4000u}) {
    reset(2); mqttCmd(START88); CHECK(runUntil(at, 120000)); run(extra);
    if (state != at) continue;
    crash(ESP_RST_TASK_WDT); CHECK(state == at); CHECK(!pumpPin()); run(2000); CHECK(!pumpPin());
    CHECK(runUntil(ST_DRAWDOWN, 250000)); run(1500);
    printf("  treo ở %s: tổng = %.1f/88 g\n", STATE_NAMES[at], waterG);
    CHECK(fabsf(waterG - 88) < 3); CHECK(resumes == 1); CHECK(runUntil(ST_DONE, 250000));
  }
  reset(2); mqttCmd(START88); runUntil(ST_BLOOM_REST, 60000); run(35000); crash(ESP_RST_INT_WDT); run(3500); CHECK(state == ST_BLOOM_REST); CHECK(runUntil(ST_POURING, 5000));
  reset(2); mqttCmd(START88); runUntil(ST_DRAWDOWN, 200000); run(60000); crash(ESP_RST_TASK_WDT); extraG = 0; run(4000); CHECK(state == ST_DRAWDOWN); CHECK(runUntil(ST_DONE, 180000)); CHECK(!pumpPin());

  printf("Không pha tiếp khi không an toàn\n");
  auto pouring = [] { reset(2); mqttCmd(START88); runUntil(ST_POURING, 120000); run(4000); };
  pouring(); crash(ESP_RST_POWERON); CHECK(state == ST_IDLE); run(5000); CHECK(!pumpPin()); CHECK(state == ST_IDLE);
  pouring(); crash(ESP_RST_TASK_WDT); extraG = 0; run(4000); CHECK(state == ST_ERROR); CHECK(!pumpPin());        // nhấc ly
  pouring(); crash(ESP_RST_TASK_WDT); extraG += 30; run(4000); CHECK(state == ST_ERROR); CHECK(!pumpPin());      // đặt thêm vật
  pouring(); hxConnected = false; crash(ESP_RST_TASK_WDT); run(4000); CHECK(state == ST_ERROR); CHECK(!pumpPin());
  pouring(); saved.weightG += 1; crash(ESP_RST_TASK_WDT); CHECK(state == ST_IDLE); run(4000); CHECK(!pumpPin());  // bản lưu hỏng
  pouring(); mqttCmd(R"({"action":"STOP"})"); crash(ESP_RST_TASK_WDT); CHECK(state == ST_IDLE); run(4000); CHECK(!pumpPin());
  pouring(); crash(ESP_RST_TASK_WDT); run(1000); press(PIN_BTN_STOP); CHECK(state == ST_IDLE); run(5000); CHECK(!pumpPin());  // STOP lúc đang chờ
  pouring(); crash(ESP_RST_TASK_WDT); run(1000); mqttCmd(START108); CHECK(state == ST_POURING); CHECK(fabsf(recipe.targetG() - 88) < 0.01f);
  pouring(); for (int i = 0; i < RESUME_MAX; i++) { crash(ESP_RST_TASK_WDT, 100); CHECK(state == ST_POURING); }
  crash(ESP_RST_TASK_WDT, 100); CHECK(state == ST_ERROR); run(5000); CHECK(!pumpPin());

  printf("Nhiễu trên dây DT của HX711 không làm đứng vòng lặp\n");
  reset(2); hxGlitch = true; blockedReads = 0; mqttCmd(START88); CHECK(runUntil(ST_DRAWDOWN, 250000)); hxGlitch = false;
  printf("  %u lần đọc bị kẹt\n", blockedReads); CHECK(blockedReads <= 3);
  reset(2); hxConnected = false; run(2000); hxGlitch = true; blockedReads = 0; run(3000); hxGlitch = false; CHECK(blockedReads <= 1);

  printf("Mất cảm biến nhiệt độ\n");
  reset(); run(3000); CHECK(waterTempC > 90);
  g_waterC = DEVICE_DISCONNECTED_C; run(3000); CHECK(waterTempC > 90); CHECK(tempFails > 0);
  run(6000); CHECK(std::isnan(waterTempC));
}
#endif

int main() {
  for (int& p : g_pin) p = HIGH;
#if !SIMULATION_MODE
  hxConnected = false;  // chưa cắm cân thì vẫn phải khởi động được
#endif
  setup();
  if (pumpPin()) { failures++; printf("FAIL: bơm bật lúc khởi động\n"); }
  run(3000);
  tests();
  printf(failures ? "%d LỖI\n" : "TẤT CẢ ĐẠT\n", failures);
  return failures != 0;
}
