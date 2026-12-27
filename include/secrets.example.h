#pragma once
// Chép file này thành include/secrets.h rồi điền thông tin thật. secrets.h không được đưa lên git.
// ESP32-C3 chỉ bắt được Wi-Fi 2.4 GHz.

#define WIFI_SSID "ten-wifi"
#define WIFI_PASS "mat-khau-wifi"

// Tuỳ chọn: broker riêng có mật khẩu và topic riêng (nhớ đổi giống vậy trong Node-RED)
// #define MQTT_HOST "192.168.1.10"
// #define MQTT_PORT 1883
// #define MQTT_USER "ten"
// #define MQTT_PASS "mat-khau"
// #define TOPIC_PREFIX "phy3640/chuoi-rieng-cua-ban/coffee"
