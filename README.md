# PHY3640 - IoT Gravimetric Coffee Brewer
**Hệ thống pha cà phê phin tự động, kiểm soát theo khối lượng nước thực tế**

> Đồ án cuối kỳ môn **PHY3640 – IoT Apps Dev (Fall 2026)** · ESP32-C3-Zero · PlatformIO/Arduino · MQTT · Node-RED Dashboard 2.0 · Wokwi

---

## 1. Đặt bài toán & Cảm hứng thực tế (Problem Statement & Motivation)

### Nhu cầu thực tế
Trong quá trình học tập và làm việc kỹ thuật vào ban đêm, việc pha một ly cà phê phin thường gặp hai vấn đề lớn:
1. **Sai lệch tỷ lệ chiết xuất (Brew Ratio):** Các máy pha cà phê dân dụng giá rẻ chỉ bơm nước dựa trên thời gian cố định (Timed Dosing). Khi bột cà phê nén chặt hoặc mịn hơn, nước chảy chậm làm lệch tỷ lệ bột : nước mong muốn, khiến cà phê lúc quá đắng gắt, lúc lại quá nhạt.
2. **Bỏ qua giai đoạn ủ (Blooming Phase):** Cà phê rang xay cần được rót một lượng nước nhỏ (máy dùng 1,3–1,4 lần khối lượng bột, hợp với phin nhỏ) và nghỉ 30–40 giây để giải phóng khí $CO_2$ trước khi rót phần nước chính. Rót tay thủ công rất dễ quên căn giờ hoặc rót quá tay.

### Tính sáng tạo & Cảm hứng từ Hackaday
Lấy cảm hứng từ các cân cà phê thông minh đắt đỏ (như Acaia Lunar) và các dự án máy pha tự động mã nguồn mở trên **Hackaday.io**, dự án này xây dựng một **hệ thống điều khiển vòng kín theo trọng lượng (Closed-Loop Gravimetric Control)**:
- Thay vì đếm giây mù quáng, **ESP32-C3-Zero** đọc khối lượng nước thực tế chảy vào phin/cốc theo thời gian thực qua cảm biến lực **Loadcell + HX711** để tính **tốc độ dòng chảy tức thời ($\text{Flow Rate} = \Delta m / \Delta t$, đơn vị $\text{g/s}$)**.
- Tự động đóng ngắt **bơm nhu động qua relay** và quét góc **động cơ Servo** để phân bổ nước đều trên bề mặt bột cà phê.
- Đồng bộ toàn bộ **Đường cong chiết xuất (Extraction Curve)** lên **Node-RED Dashboard** qua giao thức **MQTT**, cho phép chọn công thức phin, nhập lượng bột và bắt đầu pha từ điện thoại.

### Bài toán vật lý & Kiến trúc bàn cân (Cách A – Phin nhôm nhỏ)
- **Kiến trúc Cách A (đặt chung cả Ly + Phin nhôm nhỏ ~170 ml lên bàn cân Loadcell 5 kg):** tổng khối lượng ly, phin, bột và nước chỉ vài trăm gam, thấp hơn nhiều so với giới hạn 5 kg. Trong lúc bơm chạy, Loadcell đo trực tiếp **khối lượng nước bơm vào phin** theo thời gian thực → điều khiển bơm vòng kín, dừng sát mục tiêu và chặn khi vượt mức an toàn.
- **Loadcell (strain gauge) + cầu Wheatstone:** lực làm thanh nhôm biến dạng → điện trở strain gauge thay đổi → cầu Wheatstone cho ra điện áp vi sai cỡ mV → **HX711** (ADC 24-bit, khuếch đại PGA 128) → ESP32-C3-Zero.
- **Lưu lượng khối lượng:** $\dot m = \dfrac{m(t) - m(t-\Delta t)}{\Delta t}$ (g/s), tính trên cửa sổ trượt 8 mẫu (~1,4 s) sau bộ lọc EMA (`EMA_ALPHA = 0.22`) để giảm nhiễu cho Loadcell 5 kg.
- **Điều khiển vòng kín:** relay chỉ đóng hoặc ngắt nên bơm chạy liên tục khi còn xa mục tiêu, đồng thời firmware đo lưu lượng thật $\dot m$. Khi còn < 8 g, bơm nhấp từng nhịp: mỗi nhịp dài $0.7\,\Delta m_{\text{còn thiếu}} / \dot m$ (200–1500 ms), rồi nghỉ 1,5 s chờ cân ổn định và tính nhịp tiếp theo. Có giới hạn cứng $130\ \text{g}$ chống tràn phin nhỏ. Tốc độ rót do bơm và nguồn 5V quyết định, firmware không điều tốc được.
- **Bảo toàn khối lượng ở giai đoạn nhỏ giọt (Stage 3):** khi bơm đã tắt, nước chỉ di chuyển nội bộ từ phin xuống ly trên cùng một bàn cân nên tổng khối lượng hệ không đổi ($\dot m \approx 0$). Vì vậy Stage 3 chuyển sang **đếm ngược thời gian nhỏ giọt** (`drawdown_time_s`, mặc định 240 s cho phin nhôm) rồi báo trên Dashboard và chớp LED chậm khi hoàn tất.
- **Nhiệt độ:** DS18B20 giám sát bình nước trong khoảng $88^\circ\text{C} - 95^\circ\text{C}$ (bù hao nhiệt ~2–4°C khi qua ống silicone và phin nhôm).

---

## 2. Nội dung chính & Tính năng hệ thống (Key Features)

1. **Tự trừ bì (Auto-Tare):** bấm START là máy tự về 0 g với mọi thứ đang trên cân (ly, phin, bột, nắp gài) trong khoảng 1 giây rồi mới bơm. Nút TARE chỉ cần khi cân bột.
2. **Chu trình pha phin 3 giai đoạn:**
   - **Stage 1 – Ủ cà phê:** bơm lượng nước ủ (ví dụ 18 g cho 14 g bột), dừng bơm và đếm ngược để bột thoát khí $CO_2$.
   - **Stage 2 – Rót nước chính:** bơm phần còn lại đến đúng mục tiêu (ví dụ 56 g cho 14 g bột, tỷ lệ `1:4`) trong khi servo quét vòi (`35°–55°`). 8 g cuối bơm nhấp từng nhịp để dừng sát mục tiêu.
   - **Stage 3 – Chờ nhỏ giọt:** đếm ngược trên Dashboard, xong thì LED chớp chậm và Dashboard hiện thông báo.
3. **Chọn lượng bột theo cỡ phin:** nhập 8–30 g trên Dashboard (mặc định 14 g), nước được tính theo công thức, không phải nạp lại firmware. Dòng *Sẽ pha* cho xem trước kết quả.

   | Công thức | Tổng nước | Nước ủ | Ví dụ với 14 g bột |
   | :--- | :--- | :--- | :--- |
   | Phin Sữa Đá | bột × 4 | bột × 1,3 | ủ 18 g, tổng 56 g |
   | Phin Đen Đá | bột × 4,5 | bột × 1,3 | ủ 18 g, tổng 63 g |
   | Phin Đen Nóng | bột × 6 | bột × 1,4 | ủ 20 g, tổng 84 g |

   Lượng bột làm tổng nước vượt **130 g** thì không bấm START được.
4. **Chỉnh cân trên Dashboard:** đặt vật đã biết khối lượng lên cân, nhập số gam và bấm **LƯU HIỆU CHUẨN**. Hệ số lưu trong flash nên mất điện không mất (xem [Hiệu chuẩn Loadcell](#hiệu-chuẩn-loadcell-5-kg)).
5. **Giám sát nhiệt độ nước:** cảnh báo khi nước ngoài $88^\circ\text{C} - 95^\circ\text{C}$ hoặc mất cảm biến quá 6 giây. Mặc định chỉ cảnh báo để còn thử bằng nước nguội; đặt `REQUIRE_TEMP_OK 1` trong `include/config.h` để máy từ chối START khi nước chưa đạt.
6. **Đồ thị thời gian thực:** tổng khối lượng nước (g) và tốc độ rót (g/s).
7. **Ngắt bơm khi có lỗi:** 15 s khối lượng không tăng (hết nước), mất tín hiệu cân quá 1 s, ly/phin bị nhấc (tụt > 20 g), vượt mức nước của giai đoạn +10 g hoặc vượt 130 g, bấm nút **STOP** hay gửi lệnh `STOP`. START gửi trong lúc đang pha bị bỏ qua.
8. **Tự pha tiếp sau khi chip treo:** xem [Chống treo và chống nhiễu](#chống-treo-và-chống-nhiễu-từ-bơm).
9. **Không phụ thuộc mạng khi đang pha:** Wi-Fi/MQTT chạy ở task riêng, mất mạng giữa chừng thì cân, nút STOP và việc ngắt bơm vẫn hoạt động.

### Chống treo và chống nhiễu từ bơm
Chip từng treo giữa mẻ pha thật. Một nguyên nhân đã tái hiện được trên board nằm ở phần mềm: với `Serial.setTxTimeoutMs(0)`, core Arduino 2.0.17 chờ vô tận khi bộ đệm log USB đầy mà cổng COM đã mở rồi đóng lại, nên board mất kết nối hoặc bị watchdog khởi động lại. Đặt 5 ms thì gửi 200 lệnh liên tiếp không còn treo.

Mô-tơ bơm cũng phát nhiễu điện vào dây cảm biến. Firmware xử lý ở ba lớp:

- **Giảm khả năng treo:** trong 100 ms sau khi relay đóng/cắt, máy không đọc cân và cảm biến nhiệt; servo chờ 400 ms rồi mới quay để không khởi động cùng lúc với bơm. Trước khi đọc HX711, firmware kiểm tra chân DT giữ mức LOW thật, vì `HX711::read()` chờ không giới hạn nếu DT chỉ chớp LOW do nhiễu.
- **Dừng an toàn khi treo:** quá 2 giây không phản hồi thì watchdog khởi động lại chip và relay nhả, bơm tắt.
- **Pha tiếp mẻ dở:** công thức, điểm 0 của cân và giai đoạn đang chạy được giữ trong RAM RTC. Khởi động lại xong, máy chờ 3 giây với bơm tắt rồi so số cân:

  | Tình huống | Máy làm gì |
  | :--- | :--- |
  | Số cân còn khớp (nhẹ hơn tối đa 5 g, nặng hơn tối đa 10 g) | Pha tiếp từ giai đoạn đang dở |
  | Ly bị nhấc, đặt thêm vật, mất tín hiệu cân | Báo lỗi, không bơm |
  | Treo lần thứ 4 trong cùng một mẻ | Báo lỗi, không bơm |
  | Mất điện, bấm reset, đã bấm STOP | Về trạng thái nghỉ |

  Khi Dashboard hiện *"Chip vua bi treo, dang kiem tra can de pha tiep"* thì **đừng chạm vào ly**.

Các biện pháp này giúp máy chịu được nhiễu chứ không loại bỏ nhiễu. Trong bài thử bật tắt bơm liên tục (chạy khô), cảm biến nhiệt đọc hỏng khoảng 1/3 số lần; trong mẻ pha thật lúc 12:25 thì chỉ 1 lần. Nên đi dây cảm biến nhiệt và dây cân tách khỏi dây bơm và relay, xoắn hai dây bơm vào nhau, gắn diode 1N4007 và tụ 104 ngay tại hai chân mô-tơ.

### Kết quả trên máy thật (28/12/2026)
Phin Đen Đá, 9 g bột, mục tiêu 12 g nước ủ và 40,5 g tổng:

| Mẻ | Nước ủ | Lúc rót xong | Ghi chú |
| :--- | :--- | :--- | :--- |
| 12:05 | 11,8 g | 40,1 g | Board khởi động lại một lần do lỗi log USB, tự pha tiếp đến hết |
| 12:25 | 11,5 g | 40 g | Sau khi sửa lỗi log USB, không treo |

---

## 3. Sơ đồ khối hệ thống (System Block Diagram)

```mermaid
graph TB
    subgraph "Khối Cảm Biến (Sensors)"
        LC[Loadcell 5kg + ADC HX711<br/>Đo khối lượng & Lưu lượng g/s]
        TEMP[Cảm biến DS18B20<br/>Đo nhiệt độ bình nước]
        BTN[Nút nhấn vật lý<br/>Tare / Dừng khẩn cấp]
    end

    subgraph "Khối Xử Lý Trung Tâm (Controller)"
        ESP[ESP32-C3-Zero<br/>Firmware: PlatformIO / Arduino Framework<br/>State Machine + Digital Filter + MQTT Client]
    end

    subgraph "Khối Thực Thi (Actuators)"
        PUMP[Bơm nhu động 5V ống Silicone<br/>Bật/tắt qua relay KY-019, nguồn 5V riêng]
        SERVO[Động cơ Servo MG90S<br/>Quét góc vòi nước đều mặt phin]
        LEDS[LED trạng thái<br/>Báo bơm chạy / lỗi / pha xong]
    end

    subgraph "Tầng Giao Tiếp & Ứng Dụng (IoT Cloud)"
        BROKER((MQTT Broker<br/>broker.hivemq.com))
        NODERED[Node-RED Dashboard<br/>Web & Mobile UI<br/>Biểu đồ Extraction Curve & Chọn Recipe]
    end

    LC -->|DOUT / SCK| ESP
    TEMP -->|1-Wire GPIO| ESP
    BTN -->|GPIO, INPUT_PULLUP| ESP

    ESP -->|GPIO HIGH/LOW| PUMP
    ESP -->|PWM 50Hz| SERVO
    ESP -->|GPIO| LEDS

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
    DRAWDOWN --> DONE: hết nhỏ giọt, LED chớp chậm
    DONE --> TARING: START_BREW
    ERROR --> TARING: START_BREW
    TARING --> ERROR: cân không trừ bì được
    BLOOM_POUR --> ERROR: không có dòng chảy / mất cân / nhấc ly
    POURING --> ERROR: không có dòng chảy / mất cân / nhấc ly / quá khối lượng
    BLOOM_POUR --> IDLE: STOP
    BLOOM_REST --> IDLE: STOP
    POURING --> IDLE: STOP
    BLOOM_REST --> ERROR: mất cân / nhấc ly
    DRAWDOWN --> IDLE: STOP
    note right of ERROR
        Chip treo giữa mẻ: khởi động lại, chờ 3 s,
        số cân khớp thì trở về đúng giai đoạn đang dở
    end note
```

---

## 4. Danh sách phần cứng & Sơ đồ kết nối (Hardware & Pinout)

| Thành phần | Linh kiện cụ thể | Chân kết nối ESP32-C3-Zero | Vai trò trong hệ thống |
| :--- | :--- | :--- | :--- |
| **Vi điều khiển** | Waveshare ESP32-C3-Zero (RISC-V 160MHz, 4MB Flash) | — | Xử lý thuật toán cân, State Machine và kết nối Wi-Fi/MQTT |
| **Cảm biến trọng lượng** | Loadcell 5kg + Module HX711 | `GPIO 0` (DT), `GPIO 1` (SCK) | Đo khối lượng nước (hiển thị 0.1g, sai số thực tế ~±0.5g) và tính tốc độ chảy |
| **Cảm biến nhiệt độ** | DS18B20 (Đầu dò chống nước) | `GPIO 2` (1-Wire, trở kéo 4.7kΩ lên 3V3) | Kiểm tra nhiệt độ nước (trở kéo giúp GPIO 2 luôn HIGH khi boot) |
| **Cơ cấu bơm** | Bơm nhu động 5V ống Silicone 3×5mm + **module relay KY-019 5V** (TONGLING `JQC-3FF-S-Z`, kích HIGH) + 1N4007 + tụ 104 | `GPIO 3` (chân `S`) | Chịu nước nóng 95°C, bật/tắt bằng relay |
| **Cơ cấu đảo vòi** | Động cơ Servo MG90S | `GPIO 4` (PWM 50Hz) | Quét biên độ hẹp (`35°–55°`) đều mặt nắp gài phin nhôm ~6.5 cm |
| **Đèn trạng thái** | LED + trở 220Ω | `GPIO 6` | Sáng: bơm chạy; chớp nhanh: lỗi; chớp chậm: pha xong |
| **Nút nhấn vật lý** | 2 nút nhấn (nối GND, `INPUT_PULLUP`) | `GPIO 7` (Tare), `GPIO 8` (Stop) | Trừ bì thủ công / dừng khẩn cấp |
| **Nguồn** | USB cho ESP32 (kèm cuộn relay và servo) + **nguồn 5V riêng cho bơm** | `GND` nguồn bơm không nối với `GND` của ESP32 | Cách ly nhiễu mô-tơ khỏi vi điều khiển |
| **Khung cơ khí** | Khung bàn cân (Cách A) & giá đỡ in 3D **PETG** | — | Đặt chung Ly + Phin lên Loadcell 5kg, kẹp ngoài ống silicone, khe cách nhiệt 5 mm |

> Máy không có màn hình và còi: khối lượng, nhiệt độ, giai đoạn pha và thông báo đều xem trên Dashboard, trên máy chỉ có một LED trạng thái.
>
> **Đấu relay KY-019:** `S` → `GPIO 3`, `+` → `5V` của ESP32, `-` → `GND` của ESP32. Phía tiếp điểm: `COM` → cực (+) nguồn 5V ngoài, `NO` → cực (+) bơm, `NC` để trống; cực (−) bơm về thẳng cực (−) nguồn ngoài.
>
> **Không nối GND của nguồn bơm với GND của ESP32.** Bản trước dùng MOSFET điều tốc PWM, nguồn bơm phải chung GND với ESP32 và chip hay treo lúc bơm chạy. Nhiễu chổi than của mô-tơ là nguyên nhân bị nghi, nên máy chuyển sang relay để tách hẳn hai mạch.

![Wiring diagram](assets/wiring_diagram.svg)

<!-- Thêm ảnh máy thật và ảnh chụp mô phỏng Wokwi vào assets/ rồi bỏ comment:
![Máy đã ráp](assets/hardware_preview.jpg)
![Mô phỏng Wokwi](assets/wokwi_simulation.jpg)
-->
*(Sơ đồ mạch mô phỏng Wokwi cho ESP32-C3 có sẵn trong [`diagram.json`](diagram.json). Trên Wokwi, một LED thay cho relay và bơm.)*

---

## 5. Thiết kế Giao thức MQTT (MQTT Topic Architecture)

- **MQTT Broker:** `broker.hivemq.com`, port `1883` (TCP, không mã hoá). Đổi broker bằng `MQTT_HOST`, `MQTT_PORT` trong `include/secrets.h`; firmware chưa hỗ trợ TLS.
- **Topic Publish (ESP32-C3-Zero gửi dữ liệu lên Node-RED mỗi 250 ms):**
  - Topic: `phy3640/quang/coffee/telemetry`
  ```json
  {
    "state": "POURING",
    "weight_g": 41.2,
    "target_g": 56.0,
    "flow_rate_gps": 1.8,
    "water_temp_c": 91.5,
    "elapsed_s": 62,
    "servo_angle": 45,
    "pump_on": true,
    "scale_ok": true
  }
  ```
  Các trường khác:

  | Trường | Ý nghĩa |
  | :--- | :--- |
  | `recipe`, `message` | Công thức đang dùng, thông báo gần nhất |
  | `temp_ok` | Nước trong khoảng 88–95 °C. Mất cảm biến thì không có `temp_ok` và `water_temp_c` |
  | `cal_factor`, `cal_seq` | Hệ số cân, số lần chỉnh cân từ khi khởi động |
  | `boot` | Lý do khởi động gần nhất (`esp_reset_reason`): 0 không rõ (thường gặp sau khi nạp qua USB), 1 cấp điện, 4 lỗi phần mềm, 5–7 watchdog, 9 sụt áp |
  | `resumes` | Số lần mẻ này đã pha tiếp sau khi treo |
  | `temp_fails` | Số lần đọc cảm biến nhiệt hỏng từ khi khởi động, dùng để so mức nhiễu khi đổi cách đi dây |

- **Topic Subscribe (Node-RED gửi lệnh cấu hình và điều khiển xuống ESP32-C3-Zero):**
  - Topic: `phy3640/quang/coffee/command`
  ```json
  {
    "action": "START_BREW",
    "recipe_name": "Phin_Sua_Da",
    "coffee_dose_g": 14.0,
    "ratio": 4.0,
    "bloom_water_g": 18.0,
    "bloom_time_s": 40,
    "drawdown_time_s": 240
  }
  ```
  Các `action` khác: `STOP`, `TARE`, `CALIBRATE` (kèm `known_g`, số gam của vật chuẩn), `CAL_RESET`.
- **Topic trạng thái thiết bị:** `phy3640/quang/coffee/status` (`online` / `offline` – Last Will, retained).

---

## 6. Cấu trúc repo & Cách chạy thử

```
├── platformio.ini          # 2 môi trường: esp32-c3-zero (phần cứng thật) và wokwi (SIMULATION_MODE=1)
├── include/config.h        # Cấu hình GPIO (ESP32-C3-Zero), Wi-Fi, MQTT, thông số điều khiển & mô phỏng
├── include/secrets.example.h  # Mẫu Wi-Fi/MQTT riêng, chép thành secrets.h (không đưa lên git)
├── src/main.cpp            # Firmware: state machine, EMA, flow rate, điều khiển bơm, MQTT
├── diagram.json            # Sơ đồ mạch Wokwi (board-esp32-c3-devkitm-1)
├── wokwi.toml              # Cấu hình Wokwi for VS Code (dùng firmware env wokwi)
├── tools/make_wokwi_sketch.py  # Sinh gói wokwi/ từ src/ + include/
├── wokwi/                  # Gói chạy trên Wokwi Web (tự sinh, không sửa tay)
├── test/host/              # Test chạy trên máy tính với cân và bơm giả lập (không cần board)
├── nodered/flows.json      # Flow Node-RED + Dashboard 2.0
└── assets/                 # Sơ đồ đấu dây
```

1. **Điền Wi-Fi:** chép `include/secrets.example.h` thành `include/secrets.h` rồi điền tên và mật khẩu Wi-Fi 2.4 GHz. File này nằm trong `.gitignore`. Chưa điền thì máy vẫn pha được qua Serial, chỉ không có Dashboard.
2. **Build & nạp firmware:**
   - Phần cứng thật (**Waveshare ESP32-C3-Zero**): `pio run -e esp32-c3-zero` → nạp qua cáp USB-C bằng `pio run -e esp32-c3-zero -t upload` *(nếu chưa vào được chế độ nạp, giữ nút **BOOT**, bấm **RESET**, rồi thả **BOOT**)*.
   - Bản mô phỏng: `pio run -e wokwi`.
3. **Mô phỏng Wokwi** (bật `SIMULATION_MODE`: khối lượng nước tự tăng khi relay bơm đóng qua mô hình quán tính bậc nhất + nhiễu ±0.25 g do giọt nước rơi, nên chu trình pha chạy trọn vẹn mà không cần kéo thanh trượt HX711):
   - **Cách 1 (Wokwi Web, không cần cài gì):** mở [wokwi.com/projects/new/esp32-c3](https://wokwi.com/projects/new/esp32-c3) rồi copy 3 file trong [`wokwi/`](wokwi/): `sketch.ino` vào tab code, `diagram.json` vào tab *diagram.json*, `libraries.txt` vào tab *libraries.txt* (tạo bằng nút `+` nếu chưa có). Sau đó bấm **Play ▶**.
   - **Cách 2 (VS Code):** cài extension *Wokwi for VS Code*, chạy `pio run -e wokwi`, mở `diagram.json` rồi chọn *Wokwi: Start Simulator*.
   - *Khi chạy:* bấm **START** trên Dashboard. LED `PUMP` (thay cho relay) sáng khi bơm chạy, Servo quét vòi rót. DS18B20 đặt sẵn 91.5 °C; bấm vào cảm biến để đổi nhiệt độ và thử cảnh báo.
   - *Sửa code:* chỉ sửa trong `src/` và `include/`, sau đó chạy `python tools/make_wokwi_sketch.py` để cập nhật `wokwi/`.
4. **Node-RED (Dashboard 2.0):**
   - Cài gói dashboard: menu ☰ → *Manage palette* → *Install* → tìm `@flowfuse/node-red-dashboard` (hoặc chạy `npm install @flowfuse/node-red-dashboard` trong thư mục `~/.node-red`).
   - Menu ☰ → *Import* → chọn [`nodered/flows.json`](nodered/flows.json) → **Deploy**, rồi mở `http://localhost:1880/dashboard/coffee`.
   - Đã import bản cũ thì xoá tab *Coffee Brewer* cũ trước, hoặc chọn **Replace** khi Node-RED báo trùng node, để không có hai bộ nút cùng gửi lệnh.
   - START và TARE tự khoá khi đang pha hoặc khi 5 giây không có dữ liệu từ máy; STOP luôn bấm được. Pha xong hoặc có lỗi thì Dashboard hiện thông báo.
   - Dashboard 2.0 chỉ dùng **một** `ui-base`. Nếu máy đã có sẵn một dashboard khác, sau khi import hãy xoá node `Coffee Brewer Dashboard` trong tab *Configuration nodes* và cho trang `Máy Pha Cà Phê` dùng `ui-base` có sẵn.
5. **Đổi topic:** broker công cộng không có mật khẩu, ai biết topic cũng gửi được lệnh START/STOP. Nên đặt `TOPIC_PREFIX` riêng trong `include/secrets.h` và đổi giống vậy trong flow Node-RED, hoặc dùng broker riêng có mật khẩu (`MQTT_HOST`, `MQTT_USER`, `MQTT_PASS`).

### Pha một mẻ
1. Đặt ly và phin lên cân, bấm **TARE**, cho bột vào rồi đọc số gam.
2. Chọn công thức, nhập đúng số gam vào **Lượng bột (g)** và xem dòng *Sẽ pha*.
3. Gài nắp, đưa vòi vào phin, bỏ tay khỏi cân rồi bấm **START**. Máy tự trừ bì nên không cần TARE lại.
4. Không chạm vào ly cho đến khi Dashboard báo pha xong. Cần dừng thì bấm **STOP**; bấm START lại là pha mẻ mới từ đầu.

Node-RED khởi động lại thì lượng bột trở về 14 g.

### Test từng bộ phận qua Serial
Mở `pio device monitor` (115200 baud), gõ `HELP`. Các lệnh:

| Lệnh | Tác dụng |
| :--- | :--- |
| `STATUS` | Cân, nhiệt độ, Wi-Fi, MQTT, lý do dừng gần nhất |
| `TARE` | Trừ bì (giống nút TARE) |
| `CAL <gam>` / `CAL RESET` | Hiệu chuẩn cân và lưu vào flash / về hệ số mặc định |
| `PUMP <giây>` | Bật relay bơm, tối đa 10 giây, `STOP` để dừng |
| `SERVO <độ>` | Quay servo tới góc 0–180 |
| `HANG` | Giả lập chip treo (bơm tắt) để thử watchdog và pha tiếp |
| `START` / `STOP` | Pha với công thức gần nhất (vừa cấp điện thì là 22 g bột, **88 g nước**) / dừng ngay |

**Lần chạy đầu với nước nguội:** `STATUS` (cân và nhiệt độ phải OK) → `PUMP 3` khi vòi hứng ra cốc riêng → đặt ly và phin không có bột lên cân → nhập lượng bột nhỏ (ví dụ 9 g) trên Dashboard rồi bấm **START**, để tay sẵn ở nút STOP.

### Kiểm thử tự động
`test/host/test_brew.cpp` chạy nguyên `src/main.cpp` trên máy tính với cân, bơm và đồng hồ giả lập: pha trọn mẻ ở nhiều lưu lượng bơm, các lỗi phải ngắt bơm, chỉnh cân, treo chip rồi pha tiếp, nhiễu trên chân DT của HX711. Lệnh biên dịch ghi ở đầu file.

### Hiệu chuẩn Loadcell (5 kg)
Hệ số mặc định `377.05` đo trên loadcell thật với vật chuẩn 205,3 g. Nếu cần chỉnh lại:

**Trên Dashboard:** để cân trống → bấm TARE → đặt vật chuẩn (nên **200–500 g**), chờ số đứng yên → nhập số gam ở nhóm *Chỉnh cân* → bấm **LƯU HIỆU CHUẨN**. Kết quả vô lý (lệch quá 2 lần so với mặc định) bị từ chối. Nút về mặc định đưa hệ số trở lại `377.05`.

**Qua Serial:**
1. Để bàn cân trống, gõ `TARE`.
2. Đặt vật đã biết khối lượng (nên **200 g – 500 g**), chờ 3 giây, gõ `CAL <gam>`, ví dụ `CAL 205.3`. Hệ số mới lưu trong flash, không cần nạp lại firmware.
3. Kiểm tra lại với nhiều khối lượng khác nhau và tinh chỉnh `EMA_ALPHA` / `FLOW_WINDOW` nếu đồ thị lưu lượng bị nhiễu.

---

## 7. Ba mẹo kỹ thuật áp dụng trong dự án

1. **Mô phỏng trên Wokwi trước khi ráp mạch thật** – ESP32-C3, HX711 (5 kg), DS18B20, Servo đều có sẵn; chế độ `SIMULATION_MODE` mô phỏng luôn phần vật lý của bơm và dòng nước, nên chạy được trọn chu trình pha vòng kín.
2. **Chống nhiễu Loadcell 5 kg khi nước rơi:** firmware dùng bộ lọc **EMA** (`EMA_ALPHA = 0.22`) kết hợp cửa sổ trượt 8 mẫu (~1,4 s) để lấy đạo hàm lưu lượng $\dot m = \frac{m(t)-m(t-\Delta t)}{\Delta t}$, giúp đường cong trên Node-RED mượt và hạn chế gợn nhiễu đặc trưng của thanh 5 kg.
3. **Khung in 3D  – chống trôi điểm 0 do nhiệt (thermal drift):** thêm tấm đế cách nhiệt (PETG/PLA) có khe thoáng khí khoảng 5 mm giữa đáy cốc và bề mặt bắt vít của Loadcell, tránh cốc nóng truyền nhiệt trực tiếp vào thanh nhôm.

---

## 8. Tài liệu tham khảo (References)

1. [Hackaday.io – Open Source IoT Pour-Over Coffee Machines & Smart Scales](https://hackaday.com/?s=pour+over+coffee)
2. Avia Semiconductor, *HX711 24-Bit Analog-to-Digital Converter (ADC) for Weigh Scales Datasheet*.
3. Maxim Integrated, *DS18B20 Programmable Resolution 1-Wire Digital Thermometer Datasheet*.
4. [PlatformIO Documentation – Espressif 32 Platform](https://docs.platformio.org/en/latest/platforms/espressif32.html)
5. [FlowFuse Node-RED Dashboard 2.0](https://flows.nodered.org/node/@flowfuse/node-red-dashboard)
