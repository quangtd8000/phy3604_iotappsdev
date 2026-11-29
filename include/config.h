#pragma once
// ===================== Cấu hình hệ thống =====================

// ---- Wi-Fi (Wokwi dùng mạng "Wokwi-GUEST"; đổi sang Wi-Fi thật khi ráp mạch) ----
#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASS ""

// ---- MQTT ----
#define MQTT_HOST "broker.hivemq.com"
#define MQTT_PORT 1883
#define TOPIC_TELEMETRY "phy3640/quang/coffee/telemetry"
#define TOPIC_COMMAND   "phy3640/quang/coffee/command"
#define TOPIC_STATUS    "phy3640/quang/coffee/status"
#define TELEMETRY_PERIOD_MS 250

// ---- Chân GPIO (ESP32-S3) ----
#define PIN_HX711_DT   16
#define PIN_HX711_SCK  17
#define PIN_DS18B20     4
#define PIN_PUMP        6   // PWM -> MOSFET -> bơm
#define PIN_SERVO       5   // PWM -> Servo đảo vòi
#define PIN_BUZZER      7   // Còi Buzzer báo hiệu (phát tone PWM 2 kHz)
#define PIN_LED        15   // LED chỉ báo trạng thái
#define PIN_BTN_TARE    1   // nút Tare (nối GND, INPUT_PULLUP)
#define PIN_BTN_STOP    2   // nút dừng khẩn cấp (nối GND, INPUT_PULLUP)

// ---- Loadcell ----
// Wokwi: ~420.0983. Với loadcell thật: hiệu chuẩn bằng vật chuẩn (xem README mục Hiệu chuẩn).
#define HX711_CAL_FACTOR 420.0983f
#define EMA_ALPHA        0.30f   // bộ lọc Exponential Moving Average
#define FLOW_WINDOW      6       // số mẫu (mỗi 200ms) để tính đạo hàm lưu lượng
#define FLOW_SAMPLE_MS   200

// ---- Chế độ mô phỏng ----
// 1 = khối lượng nước được mô phỏng theo duty bơm (dùng cho Wokwi / demo, không cần kéo thanh trượt HX711)
// 0 = đọc loadcell thật qua HX711
#ifndef SIMULATION_MODE
#define SIMULATION_MODE 0
#endif
#define SIM_MAX_FLOW_GPS   3.5f   // lưu lượng bơm nhu động mini 12V khi duty = 255
#define SIM_DEAD_DUTY      40     // dưới mức duty này bơm chưa đẩy được nước
#define SIM_PUMP_TAU_S     0.4f   // hằng số thời gian quán tính của bơm + ống
#define SIM_NOISE_G        0.25f  // nhiễu do giọt nước rơi (±g)

// ---- Điều khiển bơm (tối ưu cho Phin nhôm nhỏ ~170 ml + bơm nhu động 12V) ----
#define TARGET_FLOW_GPS  1.8f    // tốc độ rót êm (g/s), không làm xô lệch nắp gài phin
#define FLOW_KI          10.0f   // hệ số bộ điều khiển dạng gia số: duty += K * sai số (duty / (g/s) mỗi chu kỳ 200 ms)
#define PUMP_DUTY_START  145
#define PUMP_DUTY_MIN    70
#define PUMP_DUTY_MAX    255
#define SLOWDOWN_ZONE_G  10.0f   // còn lại < 10g thì giảm tốc
#define STOP_OFFSET_G    0.5f    // bơm nhu động ngắt dòng tức thì, chỉ cần bù 0.5g
#define MAX_SAFE_WATER_G 130.0f  // giới hạn an toàn chống tràn phin nhôm cỡ nhỏ
#define NO_FLOW_TIMEOUT_MS 15000 // bơm chạy 15s mà khối lượng không tăng -> lỗi (hết nước/không có cốc)
#define DRAWDOWN_DEFAULT_S 240   // Cách A (Ly + Phin đặt chung trên cân): đếm ngược thời gian nhỏ giọt mặc định (4 phút)

// ---- Servo đảo vòi (biên độ hẹp cho miệng phin nhôm ~6.5 cm) ----
#define SERVO_MIN_DEG 35
#define SERVO_MAX_DEG 55
#define SERVO_STEP_MS 80

// ---- Nhiệt độ nước (bù hao nhiệt 2-4°C qua ống silicone & phin nhôm) ----
#define TEMP_MIN_C 88.0f
#define TEMP_MAX_C 95.0f
