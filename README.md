# PHY3640 - IoT Gravimetric Coffee Brewer
**Hệ thống Pha Cà Phê Phin & Pour-Over Tự Động Kiểm Soát Theo Trọng Lượng Thực Tế**

> Đồ án cuối kỳ môn **PHY3640 – IoT Apps Dev (Fall 2026)** · ESP32-S3 · PlatformIO/Arduino · MQTT · Node-RED Dashboard · Wokwi

---

## 1. Đặt bài toán & Cảm hứng thực tế (Problem Statement & Motivation)

### Nhu cầu thực tế
Trong quá trình học tập và làm việc kỹ thuật vào ban đêm, việc pha một ly cà phê Phin truyền thống hoặc Pour-Over thường gặp hai vấn đề lớn:
1. **Sai lệch tỷ lệ chiết xuất (Brew Ratio):** Các máy pha cà phê dân dụng giá rẻ chỉ bơm nước dựa trên thời gian cố định (Timed Dosing). Khi bột cà phê nén chặt hoặc mịn hơn, nước chảy chậm làm lệch hoàn toàn tỷ lệ vàng (thường là `1:12` cho Phin đậm hoặc `1:15` cho Pour-Over), khiến cà phê lúc quá đắng gắt, lúc lại quá nhạt.
2. **Bỏ qua giai đoạn ủ (Blooming Phase):** Cà phê rang xay cần được rót một lượng nước nhỏ (khoảng 2 đến 2.5 lần khối lượng bột) và nghỉ 30–40 giây để giải phóng khí $CO_2$ trước khi rót phần nước chính. Rót tay thủ công rất dễ quên căn giờ hoặc rót quá tay.

### Tính sáng tạo & Cảm hứng từ Hackaday
Lấy cảm hứng từ các cân cà phê thông minh đắt đỏ (như Acaia Lunar) và các dự án máy pha tự động mã nguồn mở trên **Hackaday.io**, dự án này xây dựng một **hệ thống điều khiển vòng kín theo trọng lượng (Closed-Loop Gravimetric Control)**:
- Thay vì đếm giây mù quáng, **ESP32-S3** đọc khối lượng nước thực tế chảy vào phin/cốc theo thời gian thực qua cảm biến lực **Loadcell + HX711** để tính **tốc độ dòng chảy tức thời ($\text{Flow Rate} = \Delta m / \Delta t$, đơn vị $\text{g/s}$)**.
- Tự động điều chỉnh xung **PWM cho bơm nhu động/bơm mini** và góc quét của **động cơ Servo** để phân bổ nước đều trên bề mặt bột cà phê.
- Đồng bộ toàn bộ **Đường cong chiết xuất (Extraction Curve)** lên **Node-RED Dashboard** qua giao thức **MQTT**, cho phép chọn công thức pha (Phin truyền thống / V60 Pour-Over) và kích hoạt pha từ điện thoại thông minh.

### Bài toán vật lý & Kiến trúc bàn cân (Cách A – Phin nhôm nhỏ)
- **Kiến trúc Cách A (đặt chung cả Ly + Phin nhôm nhỏ ~170 ml lên bàn cân Loadcell 1 kg):** tổng khối lượng tĩnh + nước chỉ khoảng ~380–450 g (nằm ngay dải chính xác nhất của Loadcell 1 kg). Trong lúc bơm chạy, Loadcell đo trực tiếp **khối lượng nước bơm vào phin** theo thời gian thực → điều khiển bơm vòng kín chính xác, không bao giờ tràn phin.
- **Loadcell (strain gauge) + cầu Wheatstone:** lực làm thanh nhôm biến dạng → điện trở strain gauge thay đổi → cầu Wheatstone cho ra điện áp vi sai cỡ mV → **HX711** (ADC 24-bit, khuếch đại PGA 128) → ESP32-S3.
- **Lưu lượng khối lượng:** $\dot m = \dfrac{m(t) - m(t-\Delta t)}{\Delta t}$ (g/s), tính trên cửa sổ trượt 6 mẫu (~1 s) sau bộ lọc EMA.
- **Điều khiển vòng kín:** bộ điều khiển dạng gia số (velocity-form, tương đương khâu tích phân I) cập nhật duty PWM của bơm nhu động 12V mỗi 200 ms theo $u_{k} = u_{k-1} + K_I\,(\dot m_{set} - \dot m_{k})$ với $K_I = 10$, giữ tốc độ rót êm ở $1.8\ \text{g/s}$ (không làm xô lệch nắp gài phin); khi còn < 10 g thì giảm tốc để dừng chính xác tại khối lượng mục tiêu (có giới hạn cứng $130\ \text{g}$ chống tràn phin nhỏ).
- **Bảo toàn khối lượng ở giai đoạn nhỏ giọt (Stage 3):** khi bơm đã tắt, nước chỉ di chuyển nội bộ từ phin xuống ly trên cùng một bàn cân nên tổng khối lượng hệ không đổi ($\dot m \approx 0$). Vì vậy Stage 3 chuyển sang **đếm ngược thời gian nhỏ giọt** (`drawdown_time_s`, mặc định 240 s cho phin nhôm) rồi báo Buzzer khi hoàn tất.
- **Nhiệt độ:** DS18B20 giám sát bình nước trong khoảng $88^\circ\text{C} - 95^\circ\text{C}$ (bù hao nhiệt ~2–4°C khi qua ống silicone và phin nhôm).

---

## 2. Nội dung chính & Tính năng hệ thống (Key Features)

1. **Cân tự động & Trừ bì thông minh (Auto-Tare):** Tự động về 0 g khi đặt cả ly + phin nhôm lên bàn cân trước khi bắt đầu chu trình.
2. **Chu trình pha Phin 3 giai đoạn (3-Stage Brewing State Machine):**
   - **Stage 1 – Pre-infusion (Ủ cà phê):** Bơm chính xác lượng nước ủ (ví dụ: 28 g nước cho 22 g bột cà phê), dừng bơm và đếm ngược 40 giây để thoát khí $CO_2$.
   - **Stage 2 – Active Extraction (Rót nước chính kiểm soát lưu lượng):** Bơm phần nước còn lại đến đúng khối lượng mục tiêu (ví dụ: 88 g cho *Phin Đậm / Sữa Đá* tỷ lệ `1:4`) trong khi Servo quét biên độ hẹp (`35°–55°`) đều trên nắp gài phin, duy trì tốc độ rót êm $1.8\text{ g/s}$.
   - **Stage 3 – Drawdown & Alert (Chờ nhỏ giọt & Báo hiệu):** Đếm ngược thời gian rút nước của phin và hiển thị trực tiếp lên Dashboard; phát âm báo qua **Loa/Buzzer** khi ly cà phê đã nhỏ giọt xong.
3. **Giám sát nhiệt độ nước (Thermal Interlock):** Đọc nhiệt độ bình nước qua cảm biến **DS18B20**; cảnh báo trên Dashboard nếu nước nằm ngoài ngưỡng chiết xuất tiêu chuẩn ($88^\circ\text{C} - 95^\circ\text{C}$).
4. **Điều khiển & Giám sát qua MQTT + Node-RED Dashboard 2.0:**
   - Chọn cấu hình pha tối ưu cho Phin nhôm nhỏ: *Phin Đậm / Sữa Đá (`1:4`, 88 g nước)*, *Phin Đen Đá (`1:4.5`, 90 g nước)*, *Phin Đen Nóng Dịu (`1:6`, 108 g nước)*.
   - Đồ thị thời gian thực hiển thị song song **Tổng khối lượng nước (g)** và **Tốc độ rót (g/s)**.
5. **An toàn chống tràn phin:** dừng bơm khi 15 s không thấy khối lượng tăng (hết nước / lệch cốc), khi vượt mục tiêu +10 g hoặc vượt trần an toàn **130 g** của phin nhôm nhỏ, hoặc khi bấm nút **STOP** / gửi lệnh `STOP`.

---

## 3. Sơ đồ khối hệ thống (System Block Diagram)

```mermaid
graph TB
    subgraph "Khối Cảm Biến (Sensors)"
        LC[Loadcell 1kg + ADC HX711<br/>Đo khối lượng & Lưu lượng g/s]
        TEMP[Cảm biến DS18B20<br/>Đo nhiệt độ nước đầu vào]
        BTN[Nút nhấn vật lý<br/>Tare / Start-Stop khẩn cấp]
    end

    subgraph "Khối Xử Lý Trung Tâm (Controller)"
        ESP[ESP32-S3 DevKitC-1<br/>Firmware: PlatformIO / Arduino Framework<br/>State Machine + Digital Filter + MQTT Client]
    end

    subgraph "Khối Thực Thi (Actuators)"
        PUMP[Bơm nước Mini 5V-12V<br/>Điều tốc PWM qua MOSFET]
        SERVO[Động cơ Servo SG90/MG90S<br/>Quét góc vòi nước đều mặt phin]
        AUDIO[Loa Buzzer & LED trạng thái<br/>Báo hiệu trạng thái pha]
        TFT[Màn hình hiển thị tại chỗ<br/>Hiển thị Gram, Nhiệt độ, Timer]
    end

    subgraph "Tầng Giao Tiếp & Ứng Dụng (IoT Cloud)"
        BROKER((MQTT Broker Online<br/>HiveMQ / EMQX))
        NODERED[Node-RED Dashboard<br/>Web & Mobile UI<br/>Biểu đồ Extraction Curve & Chọn Recipe]
    end

    LC -->|DOUT / SCK| ESP
    TEMP -->|1-Wire GPIO| ESP
    BTN -->|GPIO Interrupt| ESP

    ESP -->|PWM Signal| PUMP
    ESP -->|PWM 50Hz| SERVO
    ESP -->|GPIO / Tone| AUDIO
    ESP -->|SPI / I2C| TFT

    ESP <==>|"Wi-Fi / MQTT (JSON)"| BROKER
    BROKER <==>|"Pub / Sub"| NODERED
```

### Máy trạng thái (Firmware State Machine)

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> TARING: START_BREW
    TARING --> BLOOM_POUR: tare xong
    BLOOM_POUR --> BLOOM_REST: đạt bloom_water_g
    BLOOM_REST --> POURING: hết bloom_time_s
    POURING --> DRAWDOWN: đạt target_g
    DRAWDOWN --> DONE: hết nhỏ giọt, buzzer báo xong
    DONE --> TARING: START_BREW
    BLOOM_POUR --> ERROR: không có dòng chảy
    POURING --> ERROR: không có dòng chảy / quá khối lượng
    BLOOM_POUR --> IDLE: STOP
    BLOOM_REST --> IDLE: STOP
    POURING --> IDLE: STOP
```

---

## 4. Danh sách phần cứng & Sơ đồ kết nối (Hardware & Pinout)

| Thành phần | Linh kiện cụ thể | Chân kết nối ESP32-S3 | Vai trò trong hệ thống |
| :--- | :--- | :--- | :--- |
| **Vi điều khiển** | ESP32-S3 DevKitC-1 (Xtensa dual-core LX7 240MHz) | — | Xử lý thuật toán cân, State Machine và kết nối Wi-Fi/MQTT |
| **Cảm biến trọng lượng** | Loadcell 1kg + Module HX711 | `GPIO 16` (DT), `GPIO 17` (SCK) | Đo khối lượng nước (độ phân giải 0.1g) và tính tốc độ chảy |
| **Cảm biến nhiệt độ** | DS18B20 (Đầu dò chống nước) | `GPIO 4` (1-Wire, trở kéo 4.7kΩ) | Kiểm tra nhiệt độ nước trước và trong khi pha |
| **Cơ cấu bơm** | Bơm nhu động 12V ống Silicone thực phẩm + MOSFET | `GPIO 6` (PWM 1kHz) | Chịu nước nóng 95°C, ngắt dòng tức thì chống nhỏ giọt dư |
| **Cơ cấu đảo vòi** | Động cơ Servo MG90S | `GPIO 5` (PWM 50Hz) | Quét biên độ hẹp (`35°–55°`) đều mặt nắp gài phin nhôm ~6.5 cm |
| **Âm thanh & Đèn** | Buzzer + LED trạng thái | `GPIO 7` (Buzzer), `GPIO 15` (LED) | Phát âm báo khi hoàn tất giai đoạn ủ và khi pha xong |
| **Nút nhấn vật lý** | 2 nút nhấn (nối GND, `INPUT_PULLUP`) | `GPIO 1` (Tare), `GPIO 2` (Stop) | Trừ bì thủ công / dừng khẩn cấp |
| **Hiển thị tại chỗ** | Màn hình TFT 128x128 / OLED | `GPIO 8` (SDA), `GPIO 9` (SCL) | Hiển thị khối lượng, thời gian và trạng thái ngay trên máy *(mở rộng I2C/SPI)* |
| **Khung cơ khí** | Khung bàn cân (Cách A) & giá đỡ in 3D **PETG** | — | Đặt chung Ly + Phin lên Loadcell 1kg, kẹp ngoài ống silicone, có khe cách nhiệt 5 mm |

![Wiring diagram](assets/wiring_diagram.svg)

### Ảnh chụp phần cứng dự kiến & Mô phỏng Wokwi
![Wokwi Simulation](assets/wokwi_simulation.jpg)
<!-- Thêm ảnh chụp linh kiện thực tế vào thư mục assets/ rồi bỏ comment dòng dưới:
![Hardware Components](assets/hardware_preview.jpg)
-->
*(Mạch mô phỏng ESP32-S3 chạy trên Wokwi. Sơ đồ mạch có sẵn trong [`diagram.json`](diagram.json).)*

---

## 5. Thiết kế Giao thức MQTT (MQTT Topic Architecture)

- **MQTT Broker:** `broker.hivemq.com` (hoặc EMQX Cloud cá nhân), Port `1883` (TCP) / `8883` (TLS).
- **Topic Publish (ESP32-S3 gửi dữ liệu lên Node-RED mỗi 250ms khi đang pha):**
  - Topic: `phy3640/quang/coffee/telemetry`
  ```json
  {
    "state": "POURING",
    "weight_g": 64.2,
    "target_g": 88.0,
    "flow_rate_gps": 1.8,
    "water_temp_c": 91.5,
    "elapsed_s": 62,
    "servo_angle": 45
  }
  ```
  *(Firmware gửi thêm các trường `recipe`, `temp_ok`, `pump_duty`, `message`.)*
- **Topic Subscribe (Node-RED gửi lệnh cấu hình và điều khiển xuống ESP32-S3):**
  - Topic: `phy3640/quang/coffee/command`
  ```json
  {
    "action": "START_BREW",
    "recipe_name": "Phin_Sua_Da",
    "coffee_dose_g": 22.0,
    "ratio": 4.0,
    "bloom_water_g": 28.0,
    "bloom_time_s": 40,
    "drawdown_time_s": 240
  }
  ```
  Các `action` khác: `STOP`, `TARE`.
- **Topic trạng thái thiết bị:** `phy3640/quang/coffee/status` (`online` / `offline` – Last Will, retained).

---

## 6. Cấu trúc repo & Cách chạy thử

```
├── platformio.ini          # 2 môi trường: esp32-s3-devkitc-1 (phần cứng thật) và wokwi (SIMULATION_MODE=1)
├── include/config.h        # Cấu hình GPIO (ESP32-S3), Wi-Fi, MQTT, thông số điều khiển & mô phỏng
├── src/main.cpp            # Firmware: state machine, EMA, flow rate, điều khiển bơm, MQTT
├── diagram.json            # Sơ đồ mạch Wokwi (board-esp32-s3-devkitc-1)
├── wokwi.toml              # Cấu hình Wokwi for VS Code (dùng firmware env wokwi)
├── tools/make_wokwi_sketch.py  # Sinh gói wokwi/ từ src/ + include/
├── wokwi/                  # Gói chạy trên Wokwi Web (tự sinh, không sửa tay)
├── nodered/flows.json      # Flow Node-RED + Dashboard 2.0
└── assets/                 # Sơ đồ đấu dây, ảnh phần cứng, ảnh Wokwi
```

1. **Build firmware:**
   - Phần cứng thật: `pio run -e esp32-s3-devkitc-1` → nạp bằng `pio run -e esp32-s3-devkitc-1 -t upload` (cắm cổng **UART** của DevKitC-1).
   - Bản mô phỏng: `pio run -e wokwi`.
2. **Mô phỏng Wokwi** (bật `SIMULATION_MODE`: khối lượng nước tự tăng theo duty bơm qua mô hình quán tính bậc nhất + nhiễu ±0.3 g do giọt nước rơi, nên chu trình pha chạy trọn vẹn mà không cần kéo thanh trượt HX711):
   - **Cách 1 (Wokwi Web, không cần cài gì):** mở [wokwi.com/projects/new/esp32-s3](https://wokwi.com/projects/new/esp32-s3) rồi copy 3 file trong [`wokwi/`](wokwi/): `sketch.ino` vào tab code, `diagram.json` vào tab *diagram.json*, `libraries.txt` vào tab *libraries.txt* (tạo bằng nút `+` nếu chưa có). Sau đó bấm **Play ▶**.
   - **Cách 2 (VS Code):** cài extension *Wokwi for VS Code*, chạy `pio run -e wokwi`, mở `diagram.json` rồi chọn *Wokwi: Start Simulator*.
   - *Khi chạy:* bấm **START** trên Dashboard. LED `PUMP` đổi độ sáng theo duty PWM, Servo quét vòi rót, Buzzer kêu khi hết giai đoạn ủ và khi pha xong. DS18B20 đặt sẵn 91.5 °C; bấm vào cảm biến để đổi nhiệt độ và thử cảnh báo.
   - *Sửa code:* chỉ sửa trong `src/` và `include/`, sau đó chạy `python tools/make_wokwi_sketch.py` để cập nhật `wokwi/`.
3. **Node-RED (Dashboard 2.0):**
   - Cài gói dashboard: menu ☰ → *Manage palette* → *Install* → tìm `@flowfuse/node-red-dashboard` (hoặc chạy `npm install @flowfuse/node-red-dashboard` trong thư mục `~/.node-red`).
   - Menu ☰ → *Import* → chọn [`nodered/flows.json`](nodered/flows.json) → **Deploy**, rồi mở `http://localhost:1880/dashboard/coffee`.
   - Dashboard 2.0 chỉ dùng **một** `ui-base`. Nếu máy đã có sẵn một dashboard khác, sau khi import hãy xoá node `Coffee Brewer Dashboard` trong tab *Configuration nodes* và cho trang `Máy Pha Cà Phê` dùng `ui-base` có sẵn.
4. **Đổi topic:** nếu dùng broker công cộng, nên đổi `quang` trong topic thành chuỗi riêng để tránh trùng với người khác (sửa ở `include/config.h` và flow Node-RED).

### Hiệu chuẩn Loadcell
1. Đặt `HX711_CAL_FACTOR = 1.0`, nạp firmware, ghi lại giá trị thô khi đặt vật chuẩn đã biết khối lượng (ví dụ cân 100 g).
2. `calibration_factor = giá_trị_thô / khối_lượng_chuẩn(g)`, cập nhật vào `include/config.h`.
3. Kiểm tra lại với nhiều khối lượng khác nhau và chỉnh `EMA_ALPHA` nếu đồ thị bị nhiễu.

---

## 7. Ba mẹo kỹ thuật áp dụng trong dự án

1. **Mô phỏng trên Wokwi trước khi ráp mạch thật** – ESP32-S3, HX711, DS18B20, Servo, Buzzer đều có sẵn; chế độ `SIMULATION_MODE` mô phỏng luôn phần vật lý của bơm và dòng nước, nên chạy được trọn chu trình pha vòng kín.
2. **Chống nhiễu Loadcell khi nước rơi:** firmware dùng bộ lọc **EMA** (`EMA_ALPHA = 0.3`) kết hợp cửa sổ trượt 6 mẫu để lấy đạo hàm lưu lượng $\dot m = \frac{m(t)-m(t-\Delta t)}{\Delta t}$, giúp đường cong trên Node-RED mượt như cân thương mại.
3. **Khung in 3D  – chống trôi điểm 0 do nhiệt (thermal drift):** thêm tấm đế cách nhiệt (PETG/PLA) có khe thoáng khí khoảng 5 mm giữa đáy cốc và bề mặt bắt vít của Loadcell, tránh cốc nóng truyền nhiệt trực tiếp vào thanh nhôm.

---

## 8. Tài liệu tham khảo (References)

1. [Hackaday.io – Open Source IoT Pour-Over Coffee Machines & Smart Scales](https://hackaday.com/?s=pour+over+coffee)
2. Avia Semiconductor, *HX711 24-Bit Analog-to-Digital Converter (ADC) for Weigh Scales Datasheet*.
3. Maxim Integrated, *DS18B20 Programmable Resolution 1-Wire Digital Thermometer Datasheet*.
4. [PlatformIO Documentation – Espressif 32 Platform](https://docs.platformio.org/en/latest/platforms/espressif32.html)
5. [Node-RED Dashboard Documentation](https://flows.nodered.org/node/node-red-dashboard)
