#pragma once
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
