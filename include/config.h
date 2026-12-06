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

// ---- Chân GPIO (Waveshare ESP32-C3-Zero & Wokwi ESP32-C3) ----
// Tránh chân USB (18, 19), chân BOOT (9), LED RGB onboard C3-Zero (10) và UART0 (20, 21).
// GPIO 2 có trở kéo 4.7kΩ lên 3V3 của DS18B20 -> luôn mức HIGH lúc khởi động (đúng chuẩn strapping ESP32-C3).
#define PIN_HX711_DT    0
#define PIN_HX711_SCK   1
#define PIN_DS18B20     2   // 1-Wire DQ (có trở kéo 4.7kΩ lên 3V3)
#define PIN_PUMP        3   // PWM 1kHz -> Gate IRF540N (qua trở 220Ω + trở kéo xuống 10kΩ) -> bơm nhu động 3-5V
#define PIN_SERVO       4   // PWM 50Hz -> Servo MG90S đảo vòi
#define PIN_BUZZER      5   // PWM 2kHz -> Còi Buzzer báo hiệu
#define PIN_LED         6   // LED chỉ báo trạng thái (qua trở 220Ω)
#define PIN_BTN_TARE    7   // nút Tare (nối GND, INPUT_PULLUP)
#define PIN_BTN_STOP    8   // nút dừng khẩn cấp (nối GND, INPUT_PULLUP, hở mạch khi boot)

// Đặt = 1 nếu lắp thêm tầng đệm NPN (2N2222/S8050) kích Gate IRF540N lên 5V (mạch đảo mức)
#define PUMP_PWM_INVERT 0

// ---- Loadcell 5kg + HX711 ----
// Wokwi (5kg): ~420.0983. Với loadcell 5kg thật (thường ~380-450): hiệu chuẩn bằng vật chuẩn 200-500g (xem README).
#define HX711_CAL_FACTOR 420.0983f
#define EMA_ALPHA        0.22f   // bộ lọc EMA mượt hơn để giảm nhiễu cho loadcell 5kg
#define FLOW_WINDOW      8       // số mẫu (mỗi 200ms -> cửa sổ ~1.4s) để tính đạo hàm lưu lượng
#define FLOW_SAMPLE_MS   200

// ---- Chế độ mô phỏng ----
// 1 = khối lượng nước được mô phỏng theo duty bơm (dùng cho Wokwi / demo, không cần kéo thanh trượt HX711)
// 0 = đọc loadcell thật qua HX711
#ifndef SIMULATION_MODE
#define SIMULATION_MODE 0
#endif
#define SIM_MAX_FLOW_GPS   3.5f   // lưu lượng bơm nhu động mini 3-5V khi duty = 255
#define SIM_DEAD_DUTY      40     // dưới mức duty này bơm chưa đẩy được nước
#define SIM_PUMP_TAU_S     0.4f   // hằng số thời gian quán tính của bơm + ống
#define SIM_NOISE_G        0.25f  // nhiễu do giọt nước rơi (±g)

// ---- Điều khiển bơm (tối ưu cho Phin nhôm nhỏ ~170 ml + bơm nhu động 3-5V) ----
#define TARGET_FLOW_GPS  1.8f    // tốc độ rót êm (g/s), không làm xô lệch nắp gài phin
#define FLOW_KI          8.0f    // hệ số bộ điều khiển dạng gia số (giữ ổn định vòng kín với EMA/cửa sổ lọc 5kg)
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
