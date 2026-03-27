# BÁO CÁO BÀI TẬP LỚN

## HỆ THỐNG GIÁM SÁT MÔI TRƯỜNG VÀ ĐIỀU KHIỂN THIẾT BỊ QUA GIAO THỨC MQTT
### (ESP32 + DHT22 + Node-RED Dashboard)

---

**Môn:** Đồ án chuyên ngành  
**GV hướng dẫn:** ...  
**Sinh viên thực hiện:** ...  

**Mã nguồn:** [https://github.com/PhanBaDu/esp32-mqtt](https://github.com/PhanBaDu/esp32-mqtt)  
**Bảo mật:** Mọi thông tin nhạy cảm (MQTT user, password, Wi-Fi password) trong tài liệu này được thay bằng `****`.

---

## MỤC LỤC

1. [Đặt vấn đề](#1-đặt-vấn-đề)  
2. [Nội dung thực hiện](#2-nội-dung-thực-hiện)  
   - 2.1. Thu thập dữ liệu môi trường (DHT22)  
   - 2.2. Truyền dữ liệu qua MQTT (HiveMQ Cloud)  
   - 2.3. Xử lý dữ liệu bằng Node-RED  
   - 2.4. Hiển thị dữ liệu trên Dashboard  
   - 2.5. Cảnh báo môi trường  
   - 2.6. Điều khiển đèn từ xa qua MQTT  
   - 2.7. Đồng bộ trạng thái thiết bị  
3. [Thiết kế mạch IoT](#3-thiết-kế-mạch-iot)  
   - 3.1. Thành phần phần cứng  
   - 3.2. Kết nối phần cứng (GPIO)  
   - 3.3. Sơ đồ mạch mô phỏng Wokwi  
   - 3.4. Giải thích các linh kiện  
4. [Nguyên lý hoạt động](#4-nguyên-lý-hoạt-động)  
   - 4.1. Sơ đồ luồng hệ thống (Flow)  
   - 4.2. Luồng giám sát: Cảm biến → Dashboard  
   - 4.3. Luồng điều khiển: Dashboard → ESP32 → LED  
   - 4.4. Luồng duy trì kết nối  
5. [Cài đặt hệ thống](#5-cài-đặt-hệ-thống)  
   - 5.1. Yêu cầu phần mềm  
   - 5.2. Cài đặt VS Code + PlatformIO IDE  
   - 5.3. Clone & mở project  
   - 5.4. Cấu hình file `include/config.h`  
   - 5.5. Build, nạp firmware và Serial Monitor  
   - 5.6. Chạy mô phỏng Wokwi  
   - 5.7. Cài đặt Node.js & Node-RED  
   - 5.8. Cài đặt node-red-dashboard  
   - 5.9. Import flow Node-RED từ `docs/node-red.mdx`  
   - 5.10. Cấu hình MQTT broker trong Node-RED  
   - 5.11. Truy cập Dashboard & kiểm tra kết nối  
6. [Kết quả thực hiện](#6-kết-quả-thực-hiện)  
   - 6.1. Các hình ảnh minh họa  
   - 6.2. Phân tích luồng hoạt động thực tế  
7. [Kết luận và hướng phát triển](#7-kết-luận-và-hướng-phát-triển)  
   - 7.1. Các công việc đã hoàn thành  
   - 7.2. Hạn chế và hướng phát triển tiếp theo  

**Phụ lục A** — Mã nguồn chương trình vi điều khiển (ESP32)  
**Phụ lục B** — Node-RED Flow (JSON) & Dashboard  
**Phụ lục C** — Các nội dung bổ sung  

---

## 1. Đặt vấn đề

Internet of Things (IoT) là xu hướng kết nối các thiết bị vật lý với mạng internet, cho phép thu thập dữ liệu từ cảm biến và điều khiển thiết bị từ xa. Trong thực tế, nhu cầu giám sát nhiệt độ, độ ẩm trong phòng lab, kho hoặc không gian nhỏ là rất thiết thực: người dùng cần biết thông số môi trường hiện tại, được cảnh báo khi vượt ngưỡng an toàn, và có thể bật/tắt hoặc điều chỉnh độ sáng thiết bị (ví dụ đèn LED) từ giao diện trình duyệt mà không cần có mặt tại chỗ.

Đề tài xây dựng một hệ thống IoT hoàn chỉnh gồm ba thành phần chính:

- **Thiết bị đầu cuối (Edge):** Vi điều khiển **ESP32** kết nối với **cảm biến DHT22** (nhiệt độ & độ ẩm) và **LED** có điều khiển PWM, hoạt động trong môi trường mô phỏng **Wokwi** và thực tế.
- **Tầng trung gian (Middleware):** **MQTT Broker** **HiveMQ Cloud** (TLS, port 8883) làm trung tâm truyền tin giữa thiết bị và giao diện.
- **Tầng ứng dụng (Application):** **Node-RED Dashboard** cung cấp giao diện giám sát trực quan (gauge, biểu đồ), cảnh báo (toast notification) và điều khiển đèn (switch, slider) hoàn toàn qua trình duyệt.

> **Lưu ý bảo mật:** Thông tin đăng nhập MQTT trong tài liệu này được thay bằng `****`. File `include/config.h` chứa thông tin thật — không đưa lên GitHub công khai sau khi nộp báo cáo.

---

## 2. Nội dung thực hiện

Hệ thống thực hiện đầy đủ bảy nội dung chính theo yêu cầu đề tài.

---

### 2.1. Thu thập dữ liệu môi trường (Cảm biến DHT22)

**Cảm biến:** DHT22 — đo nhiệt độ (°C) và độ ẩm tương đối (%) không khí.  
**Chân kết nối trên ESP32:** GPIO 15 (`DHT_PIN` trong `include/config.h`).  
**Chu kỳ đọc:** Mỗi `DHT_INTERVAL_MS = 2000` mili-giây (2 giây), được quản lý bằng timer `lastDHT` trong `main.cpp`.

**Luồng xử lý trong firmware (`src/dht.cpp`):**

1. Gọi `dht.getTempAndHumidity()` để đọc nhiệt độ & độ ẩm từ DHT22.
2. Kiểm tra trạng thái đọc qua `dht.getStatus()` — nếu lỗi thì bỏ qua chu kỳ này.
3. Cập nhật biến toàn cục `temperature`, `humidity`.
4. So sánh với ngưỡng: `THRESHOLD_TEMP = 35.0°C`, `THRESHOLD_HUMI = 65.0%` — tạo cờ `tempAlert`, `humiAlert`.
5. Ghi log ra Serial (`Serial.printf`) với định dạng:

   ```
   Temp:28.0C  Hum:65.0%  [tempAlert:0][humiAlert:1]
          [ALERT] Do am vuot nguong: 65.0% > 65.0%
   ```

6. Đóng gói **JSON** bằng `snprintf` với định dạng:

   ```json
   {
     "temperature": 28.0,
     "humidity": 65.0,
     "tempAlert": false,
     "humiAlert": true,
     "message": "Do am cao!"
   }
   ```

7. Gọi `mqtt.publish(MQTT_TOPIC_ENV_DATA, buf)` — topic **`iot/env/data`**.

> **Thông tin bảo mật:** Topic `iot/env/data` publish từ ESP32 lên HiveMQ; mật khẩu MQTT trong code được thay bằng `****` trong bản báo cáo này.

---

### 2.2. Truyền dữ liệu qua MQTT (HiveMQ Cloud)

| Thông số | Giá trị |
|----------|---------|
| **Broker** | HiveMQ Cloud *(hostname báo cáo: `****`)* |
| **Port** | **8883** — TLS |
| **Protocol** | **MQTT v3.1.1** qua `WiFiClientSecure` + `PubSubClient` |
| **Topic gửi dữ liệu môi trường** | **`iot/env/data`** — ESP32 publish |
| **Topic điều khiển LED** | **`iot/led/power/set`** — ESP32 subscribe |

**Vai trò ESP32 trong MQTT:**
- Là **publisher** trên topic `iot/env/data` — gửi dữ liệu cảm biến định kỳ.
- Là **subscriber** trên topic `iot/led/power/set` — nhận lệnh điều khiển LED từ Node-RED.

**Trong firmware (`src/network.cpp`):**
- `connectMQTT()` tạo `clientId` ngẫu nhiên (`"esp32-xxxx"`), gọi `mqtt.connect(clientId, MQTT_USER, MQTT_PASS)`.
- Khi kết nối thành công → subscribe `MQTT_TOPIC_LED_CONTROL` và in log: `[MQTT] Connected and subscribed to LED topic`.
- MQTT TLS dùng `espClient.setInsecure()` (bỏ qua xác thực certificate — phù hợp demo, cần cải thiện bảo mật ở phiên bản production).

---

### 2.3. Xử lý dữ liệu bằng Node-RED

Node-RED nhận message từ MQTT, parse JSON và phân luồng xử lý.

**Cấu trúc flow chính:**

```
[mqtt in: iot/env/data]
        │
        ▼
[HandleData: function — parse JSON + tách 5 nhánh]
   ├──[temperature]──► [temperature function]──► [ui_gauge] + [ui_chart]
   ├──[humidity]─────► [humidity function]─────► [ui_gauge] + [ui_chart]
   ├──[alert]────────► [alert function]────────► [ui_toast]
   ├──[ledState]────► [ledState function]──────► [ui_switch]
   └──[brightness]──► [brightness function]────► [ui_slider]
```

**Chi tiết các node function trong `docs/node-red.mdx`:**

| Tên node | Mã xử lý (logic chính) | Đầu ra |
|----------|------------------------|--------|
| `HandleData` | `JSON.parse(msg.payload)` nếu là string; trả về **5 bản sao** `msg.payload` cho 5 nhánh | 5 output |
| `temperature` | `msg.payload = msg.payload.temperature; return msg;` | → Gauge + Chart |
| `humidity` | `msg.payload = msg.payload.humidity; return msg;` | → Gauge + Chart |
| `alert` | `if (tempAlert || humiAlert) { msg.payload = message } else return null;` | → Toast |
| `ledState` | `if (ledState !== undefined) { msg.payload = ledState } else return null;` | → Switch đồng bộ |
| `brightness` | `if (brightness !== undefined) { msg.payload = Number(brightness) } else return null;` | → Slider đồng bộ |

---

### 2.4. Hiển thị dữ liệu trên Dashboard

**Giao diện Node-RED Dashboard** (tab **Trang Chủ**, nhóm **Nhiệt Độ**, **Độ Ẩm**):

| Thành phần | Loại | Mô tả |
|------------|------|--------|
| **Nhiệt độ hiện tại** | `ui_gauge` | Kim chỉ giá trị nhiệt độ (°C), min=0, max=50 |
| **Biểu đồ nhiệt độ** | `ui_chart` | Đồ thị đường theo thời gian thực (dạng line, HH:mm:ss) |
| **Độ ẩm hiện tại** | `ui_gauge` | Kim chỉ giá trị độ ẩm (%), min=0, max=100 |
| **Biểu đồ độ ẩm** | `ui_chart` | Đồ thị đường theo thời gian thực |

Gauge nhiệt độ dùng ba vùng màu: xanh (≤vùng an toàn), vàng (trung gian), đỏ (nguy hiểm). Biểu đồ tự động xóa điểm cũ sau 1 giờ (`removeOlderUnit: 3600`).

---

### 2.5. Cảnh báo môi trường

**Cơ chế:** Khi ESP32 phát hiện nhiệt độ > 35°C hoặc độ ẩm > 65%, firmware đặt cờ tương ứng (`tempAlert`/`humiAlert`) và gắn chuỗi `message` trong JSON.

**Luồng cảnh báo trên Node-RED:**

1. JSON từ ESP32 chứa `"tempAlert":true` và/hoặc `"humiAlert":true`.
2. Node function **`alert`** kiểm tra: nếu đúng → lấy `msg.payload.message`, gửi xuống node **`ui_toast`**.
3. Toast hiển thị ở **góc dưới bên trái** trong 3 giây (`displayTime: 3`).

**Ví dụ message khi cả hai ngưỡng bị vượt:**

```
"Nhiet do cao! Do am cao!"
```

---

### 2.6. Điều khiển đèn từ xa qua MQTT

Người dùng thao tác trên Dashboard (nhóm **Đèn**) để gửi lệnh LED qua MQTT.

**Bật / Tắt đèn (Switch)**

- Node **`ui_switch`** gửi giá trị `true` (bật) hoặc `false` (tắt).
- Function **`Format LED State`** đóng gói thành JSON: `{"ledState": true}` hoặc `{"ledState": false}`.
- Node **`mqtt out`** publish lên **`iot/led/power/set`** (QoS 1).

**Điều chỉnh độ sáng (Slider)**

- **`ui_slider`** trả giá trị số nguyên **0–100 (%)**.
- Function **`Set LED State Payload`** đóng gói: `{"brightness": 70}`.
- Node **`mqtt out`** publish lên **`iot/led/power/set`**.

**Xử lý trên ESP32 (`src/led.cpp`, hàm `mqttCallbackLed`):**

Callback kiểm tra đúng topic, ghép payload thành chuỗi, rồi xử lý theo **3 nhánh ưu tiên**:

| Nhánh | Điều kiện | Ví dụ payload | Hành động |
|-------|-----------|---------------|-----------|
| **JSON** (ưu tiên 1) | payload bắt đầu bằng `{` | `{"brightness":70}` | Đọc `brightness` → `applyBrightness()` |
| **JSON** (ưu tiên 2) | payload là JSON nhưng không có `brightness` | `{"ledState":true}` | Đặt `brightness=100` (bật full) hoặc `0` (tắt) |
| **Số thuần** | toàn bộ payload là chữ số | `70` | Coi là % → `applyBrightness(70)` |
| **Chuỗi text** | `"true"/"on"` hoặc `"false"/"off"` | `true` | Đặt `brightness=100` hoặc `0` |

**Hàm `applyBrightness()` (`src/led.cpp`):**

1. `brightness = constrain(brightness, 0, 100)` — giới hạn phạm vi.
2. `pwm = map(brightness, 0, 100, 0, PWM_MAX)` — PWM_MAX = 255 (8-bit).
3. `ledcWrite(LEDC_CHANNEL, pwm)` — xuất PWM ra **GPIO 2** (`LED_PIN`).
4. `ledState = (brightness > 0)` — cập nhật trạng thái logic.
5. Log ra Serial: `[LED] brightness: 70% -> PWM: 178`.

**Cấu hình PWM (LEDC) trong `include/config.h`:**

| Thông số | Giá trị |
|----------|---------|
| LEDC Channel | `0` |
| Tần số PWM | `5000 Hz` |
| Độ phân giải | `8 bits` → giá trị 0–255 |
| Chân GPIO | **2** (`LED_PIN`) |

---

### 2.7. Đồng bộ trạng thái thiết bị

**Mục tiêu thiết kế:** Khi trạng thái LED thay đổi (do người dùng điều khiển từ Dashboard), switch và slider trên giao diện nên phản ánh đúng trạng thái thực của thiết bị — tạo cảm giác đồng bộ hai chiều.

**Phân tích trạng thái hiện tại của hệ thống:**

- **Phía ESP32:** Biến `ledState` và `brightness` được cập nhật mỗi khi nhận lệnh từ MQTT (trong `led.cpp`). Hai biến này hoàn toàn có sẵn trong firmware.
- **Phía firmware publish:** Hàm `readAndPublishEnvData()` trong `dht.cpp` hiện **chưa** thêm `ledState` và `brightness` vào JSON `iot/env/data`. JSON chỉ gồm: `temperature`, `humidity`, `tempAlert`, `humiAlert`, `message`.
- **Phía Node-RED:** Flow trong `docs/node-red.mdx` đã có sẵn hai nhánh **ledState** và **brightness** tách từ `HandleData`, nối đến `ui_switch` và `ui_slider` để cập nhật UI.
- **Hệ quả thực tế:** Switch và slider hiện tại phản ánh thao tác người dùng gửi xuống, nhưng **chưa tự động cập nhật** khi ESP32 nhận lệnh từ nguồn khác (ví dụ: MQTT client khác hoặc điều khiển song song từ ứng dụng khác).

**Hướng cải thiện (ghi vào mục kết luận):** Mở rộng `readAndPublishEnvData()` để đọc biến `ledState` và `brightness` từ `led.cpp` (qua `extern`), thêm vào JSON payload, thì hai nhánh đồng bộ trong flow Node-RED sẽ hoạt động đầy đủ mà không cần thay đổi giao diện Dashboard.

---

## 3. Thiết kế mạch IoT

Hệ thống được thiết kế và mô phỏng hoàn chỉnh trên **Wokwi** — file **`diagram.json`** tại thư mục gốc repo, đồng thời có thể lắp mạch thật theo cùng sơ đồ.

---

### 3.1. Thành phần phần cứng

| STT | Thành phần | Mô tả |
|-----|-----------|--------|
| 1 | **ESP32 DevKit C-v4** | Vi điều khiển chính — Wi-Fi, BLE, GPIO, LEDC |
| 2 | **Cảm biến DHT22** | Đo nhiệt độ (–40~80°C, ±0.5°C) và độ ẩm (0~100% RH, ±2% RH) |
| 3 | **LED đơn (màu đỏ)** | Hiển thị trạng thái / thí nghiệm PWM |
| 4 | **Điện trở 330 Ω** | Hạn dòng bảo vệ LED và chân GPIO của ESP32 |

> **Lưu ý:** Không mô tả các linh kiện không có trong mạch (cảm biến ánh sáng, relay, LCD, buzzer…) — chỉ liệt kê đúng thiết bị đã dùng.

---

### 3.2. Kết nối phần cứng (GPIO)

| Chân ESP32 (GPIO) | Nối đến | Ghi chú |
|-------------------|---------|---------|
| **3.3 V** | DHT22 VCC | Nguồn cho cảm biến |
| **GND** | DHT22 GND | Chân nối đất chung |
| **GPIO 15** | DHT22 SDA (DATA) | Bus dữ liệu 1 dây — trùng `DHT_PIN` |
| **3.3 V** | *(không cần cho LED đơn)* | — |
| **GND** | LED Cathode (C) | Chân âm LED |
| **GPIO 2** | Điện trở 330Ω (chân 1) | PWM output — trùng `LED_PIN` |
| **GPIO 2** | *(qua điện trở 330Ω)* → LED Anode (A) | Mạch: GPIO2 → R330 → LED_A → LED_C → GND |

**Sơ đồ đấu dây đơn giản:**

```
  ESP32 3.3V ─── DHT22 VCC
  ESP32 GND ───── DHT22 GND
  ESP32 GPIO15 ─── DHT22 SDA (DATA)

  ESP32 GPIO2 ─── R330 (330Ω) ─── LED Anode (A)
  ESP32 GND ─── LED Cathode (C)
```

---

### 3.3. Sơ đồ mạch mô phỏng Wokwi

File **`diagram.json`** trong repo chứa cấu hình đầy đủ cho Wokwi (ESP32 DevKit C-v4, DHT22, LED, điện trở 330Ω, các kết nối). DHT22 trong Wokwi được thiết lập giá trị mặc định: temperature = 28°C, humidity = 65%.

*(Chèn ảnh chụp màn hình Wokwi tại đây — thể hiện rõ sơ đồ nối dây GPIO)*

---

### 3.4. Giải thích các linh kiện

**1) ESP32 DevKit C-v4**

Vi điều khiển dual-core Xtensa LX6, tích hợp Wi-Fi 802.11 b/g/n và Bluetooth. Trong project này, ESP32 đảm nhiệm: kết nối Wi-Fi, giao tiếp MQTT qua TLS, đọc cảm biến DHT22, điều khiển PWM LED thông qua LEDC peripheral.

**2) Cảm biến DHT22**

| Thông số | Giá trị |
|----------|---------|
| Nguồn cấp | 3.3 V – 5 V |
| Dải nhiệt độ | –40°C ~ +80°C |
| Sai số nhiệt độ | ±0.5°C |
| Dải độ ẩm | 0 ~ 100% RH |
| Sai số độ ẩm | ±2% RH |
| Giao tiếp | Single-wire (1-wire), chuẩn giao thức DHT của Aosong |

DHT22 trả dữ liệu theo định dạng số 40-bit: 16 bit cho độ ẩm, 16 bit cho nhiệt độ, 8 bit checksum. Thư viện `DHTesp` trong firmware đã lo phần giải mã.

**3) LED đơn + Điện trở 330Ω**

LED đỏ có điện áp hoạt động khoảng 1.8–2.2V và dòng tối đa 20mA. Điện trở 330Ω được chọn để giới hạn dòng qua LED vào khoảng **10–12mA** khi ESP32 output 3.3V: `I = (3.3V – 1.8V) / 330Ω ≈ 4.5mA` (ước tính thực tế, đủ sáng ở mức PWM cao). Không dùng LED trực tiếp mà không có điện trở vì có thể gây hỏng chân GPIO.

**4) PWM / LEDC**

ESP32 có module **LEDC** (8 channels) hỗ trợ PWM phần cứng, không dùng `analogWrite()` mà dùng `ledcWrite()`. Trong project: kênh 0, tần số 5kHz, độ phân giải 8-bit (0–255). Giá trị PWM = 0 → LED tắt hoàn toàn; PWM = 255 → LED sáng tối đa; giá trị trung gian → LED mờ dần.

---

## 4. Nguyên lý hoạt động

---

### 4.1. Sơ đồ luồng hệ thống (System Flow Diagram)

```
┌──────────┐    GPIO15     ┌──────────────────────────────────────────────────────┐
│  DHT22   │───────────────│                        ESP32                          │
│ (cảm biến)│              │  • Wi-Fi.begin()      • readAndPublishEnvData()       │
└──────────┘              │  • WiFiClientSecure    • mqttCallbackLed()             │
                           │  • PubSubClient        • ledcWrite(PWM) → GPIO2         │
        ┌──────────────┐   │         │                            │                │
        │ MQTT Broker  │   │         │ publish("iot/env/data")    │ subscribe       │
        │  HiveMQ      │   │         │ ◄───────────────────────────┤("iot/led/...") │
        │  :8883 TLS    │   │         │                             │                │
        └──────┬───────┘   └─────────┼─────────────────────────────┼────────────────┘
               │                     │                             │
               │   iot/env/data      │     iot/led/power/set        │
               │   (JSON payload)    │     (JSON / số / chuỗi)      │
               ▼                     │                             │
┌──────────────────────────────┐      │                             │
│         Node-RED            │      │                             │
│  ┌─────────────────────────┐ │      │                             │
│  │ mqtt in                 │ │      │                             │
│  │ topic: iot/env/data     │ │      │                             │
│  └───────────┬─────────────┘ │      │                             │
│              │               │      │                             │
│  ┌───────────▼──────────────┐│      │                             │
│  │ HandleData (function)   ││      │                             │
│  │ parse JSON → 5 nhánh    ││      │                             │
│  └───────┬──────┬──┬──┬────┘│      │                             │
│          │      │  │  │     │      │                             │
│   ┌──────▼──┐┌─▼──┐▼─▼──┐┌─▼──────▼───┐                        │
│   │temp/humi│ │alert│ │led│ │brightness│                        │
│   └────┬────┘ └─┬──┘ └──┬┘ └────┬──────┘                        │
│        │        │        │        │                                │
│   ┌────▼────────▼───────▼────────▼────┐                          │
│   │         Dashboard (UI)             │                          │
│   │  Gauge | Chart | Toast | Switch | Slider                     │
│   └────────────────┬───────────────────┘                          │
│                    │                                              │
│            ┌───────▼────────┐                                     │
│            │ mqtt out       │                                     │
│            │ topic: iot/led │                                     │
│            └───────┬─────────┘                                     │
└────────────────────┼──────────────────────────────────────────────┘
                     │
                     └─────────────────► (lặp lại luồng)
```

---

### 4.2. Luồng giám sát: Cảm biến → Dashboard

**Bước 1 — Đo:** DHT22 đo nhiệt độ & độ ẩm tại chân **GPIO 15**.

**Bước 2 — Đọc:** `loop()` kiểm tra timer `lastDHT`; đủ 2000ms → gọi `readAndPublishEnvData()` → đọc `dht.getTempAndHumidity()`.

**Bước 3 — Xử lý:** Tính cờ cảnh báo, log Serial, đóng gói JSON.

**Bước 4 — Gửi MQTT:** `mqtt.publish("iot/env/data", jsonBuffer)` → HiveMQ Cloud.

**Bước 5 — Node-RED nhận:** node `mqtt in` nhận payload, `HandleData` parse JSON.

**Bước 6 — Tách luồng:** HandleData trả 5 bản sao msg, mỗi bản qua function chuyên biệt → gauge, chart, toast.

**Bước 7 — Hiển thị:** Dashboard cập nhật gauge, biểu đồ tự động vẽ điểm mới theo thời gian.

---

### 4.3. Luồng điều khiển: Dashboard → ESP32 → LED

**Bước 1 — Thao tác:** Người dùng gạt **Switch** (bật/tắt) hoặc kéo **Slider** (0–100%) trên Dashboard.

**Bước 2 — Đóng gói:** Function node tương ứng tạo JSON (`{"ledState":true}` hoặc `{"brightness":70}`).

**Bước 3 — Gửi MQTT:** node `mqtt out` publish lên **`iot/led/power/set`** (QoS 1).

**Bước 4 — ESP32 nhận:** `mqtt.loop()` kích hoạt `mqttCallback(char*, byte*, unsigned int)`.

**Bước 5 — Xử lý callback:** `mqttCallbackLed()` kiểm tra topic, ghép payload, xử lý 3 nhánh (JSON / số / chuỗi) → gọi `applyBrightness()`.

**Bước 6 — Điều khiển PWM:** `ledcWrite(0, pwm)` trên **GPIO 2** → LED sáng/tắt/tối theo mức.

**Bước 7 — Log:** Serial in ra trạng thái: `[LED] brightness: 70% -> PWM: 178`.

---

### 4.4. Luồng duy trì kết nối

**Wi-Fi:**

```cpp
// main.cpp — loop()
if (WiFi.status() != WL_CONNECTED) {
    connectWiFi(); // WiFi.begin() + chờ WL_CONNECTED
}
```

**MQTT reconnect:**

```cpp
// main.cpp — loop()
if (!mqtt.connected()) {
    if (millis() - lastMQTT >= MQTT_RETRY_MS) { // 5000ms
        lastMQTT = millis();
        connectMQTT(); // Tạo clientId, mqtt.connect, subscribe LED topic
    }
}
mqtt.loop(); // Xử lý keep-alive, gọi callback
```

- Timer `lastMQTT` tránh spam reconnect liên tục (thử lại mỗi 5 giây).
- `mqtt.loop()` luôn được gọi mỗi vòng loop để duy trì session MQTT và nhận callback kịp thời.

---

## 5. Cài đặt hệ thống

Hướng dẫn từng bước để thiết lập môi trường phát triển, nạp firmware và chạy toàn bộ hệ thống. Làm theo thứ tự từ trên xuống dưới để có một hệ thống chạy hoàn chỉnh.

---

### 5.1. Yêu cầu phần mềm

| Phần mềm / công cụ | Phiên bản tối thiểu | Ghi chú |
|--------------------|--------------------|---------|
| **Visual Studio Code** | Mới nhất | Code editor chính |
| **PlatformIO IDE** (extension) | 2.x | Nạp firmware ESP32 |
| **Node.js** | 18.x LTS trở lên | Chạy Node-RED |
| **Node-RED** | 3.x | Xử lý flow & Dashboard |
| **node-red-dashboard** | 3.6.x | Giao diện giám sát & điều khiển |
| **Git** | Bất kỳ | Clone repo |

---

### 5.2. Cài đặt VS Code + PlatformIO IDE

**Bước 1 — Cài VS Code**

Truy cập [https://code.visualstudio.com/](https://code.visualstudio.com/), tải và cài đặt bản phù hợp hệ điều hành.

**Bước 2 — Cài PlatformIO IDE**

1. Mở **Extensions** trong VS Code (`Ctrl+Shift+X` / `Cmd+Shift+X`).
2. Tìm: **`PlatformIO IDE`** (publisher: **PlatformIO**).
3. Bấm **Install** và chờ cài đặt hoàn tất (PlatformIO sẽ tự động tải toolchain ESP32 khi build lần đầu — cần internet ổn định, có thể mất 5–10 phút tùy tốc độ mạng).

**Bước 3 — (Tuỳ chọn) Cài Wokwi Extension cho VS Code**

1. Trong **Extensions**, tìm **`Wokwi`**.
2. Cài extension (miễn phí cho mục đích học tập theo hướng dẫn trên wokwi.com).
3. Kích hoạt license Wokwi nếu được yêu cầu.

**Bước 4 — Cài driver USB–UART**

Nếu dùng ESP32 thật, máy tính cần nhận COM port. Cài driver phù hợp:

- **CP210x:** [https://www.silabs.com/developer-tools/usb-to-uart-bridge-vcp-drivers](https://www.silabs.com/developer-tools/usb-to-uart-bridge-vcp-drivers)
- **CH340:** tìm và cài driver CH340 theo hướng dẫn trên mạng phù hợp hệ điều hành.

---

### 5.3. Clone & mở project

**Bước 1 — Clone repository**

Mở **Terminal** (hoặc Git Bash trên Windows / Terminal trên macOS):

```bash
git clone https://github.com/PhanBaDu/esp32-mqtt.git
cd esp32-mqtt
```

**Bước 2 — Mở project trong VS Code**

- **Cách 1 (khuyến nghị):** `code .` tại thư mục vừa clone.
- **Cách 2:** Trong VS Code, **File → Open Folder…** → chọn thư mục `esp32-mqtt`.
- **Cách 3:** Nếu có file `ecosystem.code-workspace`: **File → Open Workspace from File…** → chọn `ecosystem.code-workspace`.

**Cấu trúc thư mục chính:**

```
esp32-mqtt/
├── include/
│   └── config.h          ← Cấu hình Wi-Fi, MQTT, GPIO, ngưỡng (CHỈNH Ở ĐÂY)
├── src/
│   ├── main.cpp          ← Entry point, loop chính
│   ├── network.cpp/h    ← Wi-Fi, MQTT, callback
│   ├── dht.cpp/h         ← Đọc DHT22, publish JSON
│   └── led.cpp/h         ← Điều khiển LED PWM, xử lý lệnh MQTT
├── diagram.json          ← Sơ đồ mạch Wokwi (KHÔNG cần tạo mới)
├── wokwi.toml           ← Cấu hình Wokwi, trỏ firmware sau build
├── platformio.ini       ← Board, framework, thư viện (KHÔNG cần sửa)
└── docs/
    ├── node-red.mdx     ← Node-RED flow (JSON) — dùng để Import
    └── BAO-CAO-BTL.md   ← Báo cáo hoàn chỉnh (nguồn tài liệu này)
```

---

### 5.4. Cấu hình file `include/config.h`

Mở **`include/config.h`** trong VS Code và chỉnh sửa các thông tin sau:

**Wi-Fi:**

```cpp
#define WIFI_SSID     "Tên_WiFi_của_bạn"
#define WIFI_PASSWORD "Mật_khẩu_WiFi"
```

**MQTT (HiveMQ Cloud):**

```cpp
#define MQTT_SERVER   "b1c8f2cc5cd4416fb74b671a407dc0ff.s1.eu.hivemq.cloud"
#define MQTT_PORT     8883
#define MQTT_USER     "****"          // Thay bằng tài khoản HiveMQ thật
#define MQTT_PASS     "****"          // Thay bằng mật khẩu HiveMQ thật
```

**Topic (mặc định khớp flow Node-RED — không cần sửa):**

```cpp
#define MQTT_TOPIC_ENV_DATA      "iot/env/data"     // ESP → Node-RED
#define MQTT_TOPIC_LED_CONTROL   "iot/led/power/set" // Node-RED → ESP
```

**Ngưỡng cảnh báo (tuỳ chỉnh nếu cần):**

```cpp
#define THRESHOLD_TEMP   35.0f   // °C
#define THRESHOLD_HUMI   65.0f   // %
```

> **Bảo mật:** Không commit file `config.h` chứa mật khẩu thật lên GitHub. Sau khi nộp báo cáo, nên xoay (đổi) mật khẩu MQTT trên HiveMQ Cloud để tránh lộ thông tin.

---

### 5.5. Build, nạp firmware và Serial Monitor

Trong VS Code, biểu tượng **PlatformIO** (hình dò nguyên tử) xuất hiện ở thanh bên trái.

**Bước 1 — Build firmware**

- Cách 1: Nhấn biểu tượng **✓ (Build)** ở thanh dưới cùng của VS Code.
- Cách 2: Mở **PlatformIO → Project Tasks → esp32dev → General → Build**.

Tương đương CLI:

```bash
pio run
```

> Lần đầu build, PlatformIO tự động tải toolchain ESP32 và thư viện (`PubSubClient`, `DHTesp`, `ArduinoJson`) — chờ hoàn tất.

**Bước 2 — Nạp firmware vào ESP32**

1. Cắm ESP32 vào máy tính qua cáp USB.
2. Chọn đúng **COM port** trong PlatformIO (thường ở góc dưới thanh trạng thái, ví dụ `COM3` trên Windows, `/dev/cu.SLAB_USBtoUART` trên macOS).
3. Nhấn **→ (Upload)** hoặc **PlatformIO → esp32dev → General → Upload**.

Tương đương CLI:

```bash
pio run --target upload
```

**Bước 3 — Mở Serial Monitor**

Nhấn biểu tượng **cổng Serial** (biểu tượng giắc cắm) hoặc dùng lệnh:

```bash
pio device monitor
```

Serial monitor tự động dùng baud rate **115200** (khớp `monitor_speed` trong `platformio.ini`).

**Kết quả mong đợi trên Serial Monitor:**

```
[MQTT] Connected and subscribed to LED topic
Temp:28.0C  Hum:65.0%  [tempAlert:0][humiAlert:0]
Temp:28.1C  Hum:65.1%  [tempAlert:0][humiAlert:1]
       [ALERT] Do am vuot nguong: 65.1% > 65.0%
```

---

### 5.6. Chạy mô phỏng Wokwi

> **Điều kiện:** Đã build firmware thành công (file `.pio/build/esp32dev/firmware.bin` tồn tại).

**File `wokwi.toml`** trong repo đã khai báo sẵn đường dẫn firmware:

```toml
[wokwi]
version = 1
firmware = ".pio/build/esp32dev/firmware.bin"
elf = ".pio/build/esp32dev/firmware.elf"
```

**Cách 1 — Chạy bằng Wokwi Extension trong VS Code**

1. Đảm bảo `diagram.json` đang mở trong VS Code (hoặc extension nhận diện project).
2. Nhấn **F1** → gõ **`Wokwi: Start Simulator`** → Enter.
3. Cửa sổ Wokwi mở ra với ESP32, DHT22, LED và điện trở nối đúng GPIO.

**Cách 2 — Chạy trên wokwi.com**

1. Đẩy repo lên GitHub (hoặc tải zip).
2. Truy cập [https://wokwi.com](https://wokwi.com), import project từ GitHub.
3. Wokwi tự đọc `diagram.json` và `wokwi.toml` để nạp firmware.

> **Không cần tạo sơ đồ mới:** File `diagram.json` trong repo đã vẽ đầy đủ. Chỉ chỉnh khi thay đổi linh kiện hoặc chân GPIO (và đồng thời cập nhật `config.h`).

---

### 5.7. Cài đặt Node.js & Node-RED

**Bước 1 — Cài Node.js**

Tải và cài **Node.js LTS** từ [https://nodejs.org/](https://nodejs.org/) (chọn bản Recommended for most users).

Kiểm tra cài đặt:

```bash
node --version
npm --version
```

**Bước 2 — Cài Node-RED toàn cục**

```bash
npm install -g --unsafe-perm node-red
```

Kiểm tra:

```bash
node-red --version
```

**Bước 3 — Chạy Node-RED**

```bash
node-red
```

Khi khởi động thành công, terminal hiển thị thông báo dạng:

```
Welcome to Node-RED
...
23 Mar xx:xx:xx - [info] Server now running at http://127.0.0.1:1880/
```

Mở trình duyệt tại **http://127.0.0.1:1880**.

---

### 5.8. Cài đặt node-red-dashboard

1. Trong giao diện Node-RED, nhấn **☰ (menu) → Manage Palette → Install**.
2. Tìm: **`node-red-dashboard`**.
3. Bấm **Install** → chờ cài đặt (cần internet).
4. Sau khi cài xong, bấm **Deploy**.

> Phiên bản flow trong repo tương thích với **node-red-dashboard 3.6.x** (hiển thị trong `node-red.mdx`).

---

### 5.9. Import Node-RED Flow từ `docs/node-red.mdx`

**Bước 1 — Mở file `docs/node-red.mdx`**

Trong VS Code, mở **`docs/node-red.mdx`**.

**Bước 2 — Copy toàn bộ nội dung**

- `Ctrl+A` / `Cmd+A` để chọn **toàn bộ nội dung**.
- `Ctrl+C` / `Cmd+C` để copy.

File này là một **mảng JSON** bắt đầu bằng `[{` và kết thúc bằng `}]`, chứa toàn bộ cấu hình flow (nodes, kết nối, function code, Dashboard UI).

**Bước 3 — Import vào Node-RED**

1. Trong Node-RED: nhấn **☰ → Import**.
2. Chọn thẻ **Clipboard**.
3. Paste nội dung đã copy vào ô.
4. Bấm **Import**.
5. Flow `MQTT` xuất hiện trong editor — bấm **Deploy** (nút đỏ trên góc phải).

> **Không có bước "tạo file .js" hay "paste code vào file riêng"** — toàn bộ flow (bao gồm cả code JavaScript trong các node `function`) nằm gọn trong file JSON vừa import.

---

### 5.10. Cấu hình MQTT Broker trong Node-RED

Sau khi import flow, cần khai báo thông tin HiveMQ trong node **mqtt-broker** để Node-RED kết nối đúng broker.

1. Trong editor Node-RED, tìm node **mqtt-broker** (thường nằm trong danh sách node bên trái hoặc trong flow — có thể đặt tên "MQTT").
2. Nhấn đúp để mở cấu hình.
3. Điền các trường:

   | Trường | Giá trị |
   |--------|---------|
   | **Server** | `b1c8f2cc5cd4416fb74b671a407dc0ff.s1.eu.hivemq.cloud` |
   | **Port** | `8883` |
   | | Use TLS ☑ |
   | **Username** | `****` *(tài khoản HiveMQ thật)* |
   | **Password** | `****` *(mật khẩu HiveMQ thật)* |
   | Protocol Level | `MQTT v3.1.1 (4)` |

4. Bấm **Update** → **Deploy**.

> **Lưu ý:** Username và password trong báo cáo này dùng `****`. Trên máy demo cần điền thông tin thật trùng với `include/config.h` trên ESP32.

---

### 5.11. Truy cập Dashboard & kiểm tra kết nối

**Mở Dashboard**

- Cách 1: Trong Node-RED, nhấn nút **Dashboard** (biểu tượng grid/gauge ở góc phải thanh bên).
- Cách 2: Truy cập trực tiếp **http://127.0.0.1:1880/ui** (hoặc port mà Node-RED hiển thị).

**Kiểm tra kết nối**

1. Đảm bảo ESP32 (thật hoặc Wokwi) đang chạy và kết nối MQTT thành công (`[MQTT] Connected` trên Serial Monitor).
2. Trên Dashboard, kiểm tra:
   - **Gauge nhiệt độ** và **độ ẩm** cập nhật mỗi ~2 giây.
   - **Biểu đồ** vẽ đường theo thời gian.
3. Thử kéo **Slider** độ sáng → LED trên mạch (thật hoặc Wokwi) thay đổi độ sáng.
4. Thử gạt **Switch** → LED bật/tắt hoàn toàn.
5. Thử bật Wokwi ở nhiệt độ cao (>35°C) → **Toast cảnh báo** xuất hiện.

---

## 6. Kết quả thực hiện

*(Chèn ảnh chụp màn hình tại các vị trí TODO, đặt chú thích ngắn bên dưới mỗi ảnh.)*

---

### 6.1. Các hình ảnh minh họa

| STT | Hình ảnh | Nội dung | Mô tả luồng thể hiện |
|-----|---------|----------|----------------------|
| 1 | *(TODO: chèn ảnh Wokwi)* | Sơ đồ mạch mô phỏng | GPIO15→DHT22, GPIO2→LED+R330, 3V3+GND |
| 2 | *(TODO: chèn ảnh Serial Monitor)* | Log nhiệt độ, độ ẩm, MQTT, LED | Firmware đang chạy, publish JSON, nhận lệnh |
| 3 | *(TODO: chèn ảnh Node-RED flow)* | Tab MQTT với các node & kết nối | mqtt in → HandleData → 5 nhánh → Dashboard nodes |
| 4 | *(TODO: chèn ảnh Dashboard)* | Trang Chủ: Gauge, Chart, Switch, Slider | Giao diện giám sát & điều khiển trên trình duyệt |

---

### 6.2. Phân tích luồng hoạt động thực tế

**Kịch bản 1 — Giám sát nhiệt độ & độ ẩm (Plan A)**

1. DHT22 đo được nhiệt độ 28.5°C, độ ẩm 62%.
2. ESP32 đóng gói JSON: `{"temperature":28.5,"humidity":62.0,"tempAlert":false,"humiAlert":false,"message":""}`.
3. Publish lên `iot/env/data`.
4. Node-RED nhận → `HandleData` parse → nhánh `temperature` trích giá trị 28.5 → cập nhật gauge và thêm điểm vào chart.
5. Dashboard hiển thị ngay lập tức. Chu kỳ lặp lại mỗi 2 giây.

**Kịch bản 2 — Cảnh báo khi vượt ngưỡng (Plan B)**

1. DHT22 đo nhiệt độ 36.2°C (> 35°C).
2. ESP32 đặt `"tempAlert":true`, `"message":"Nhiet do cao!"`.
3. JSON publish: `{"temperature":36.2,"humidity":62.0,"tempAlert":true,"humiAlert":false,"message":"Nhiet do cao!"}`.
4. Nhánh `temperature` → gauge đổi màu (vùng đỏ), chart vẽ điểm cao.
5. Nhánh `alert` → kiểm tra `tempAlert===true` → lấy message → `ui_toast` bật lên: **"Nhiet do cao!"**.
6. Toast hiển thị ở góc dưới bên trái trong 3 giây.

**Kịch bản 3 — Điều khiển LED từ Dashboard (Plan C)**

1. Người dùng kéo **Slider** độ sáng về 70%.
2. Function `Set LED State Payload` đóng gói: `{"brightness":70}`.
3. `mqtt out` publish lên `iot/led/power/set`.
4. ESP32 nhận → `mqttCallbackLed` kiểm tra: payload là JSON, có `brightness` → `brightness=70`.
5. `applyBrightness()`: `pwm = map(70,0,100,0,255) = 178` → `ledcWrite(0, 178)`.
6. LED GPIO2 sáng ở ~70% độ sáng. Serial in: `[LED] brightness: 70% -> PWM: 178`.

---

## 7. Kết luận và hướng phát triển

---

### 7.1. Các công việc đã hoàn thành

Hệ thống IoT hoàn chỉnh gồm ba tầng đã được triển khai và kiểm chứng:

1. **Thu thập dữ liệu môi trường** — ESP32 đọc DHT22 định kỳ 2 giây, xử lý ngưỡng, đóng gói JSON chứa nhiệt độ, độ ẩm, cờ cảnh báo và thông điệp.
2. **Truyền dữ liệu qua MQTT** — HiveMQ Cloud (TLS 8883), ESP32 vừa là publisher (telemetry) vừa là subscriber (điều khiển). Tự động reconnect Wi-Fi và MQTT khi mất kết nối.
3. **Xử lý và hiển thị** — Node-RED Dashboard với gauge nhiệt độ/độ ẩm, biểu đồ thời gian thực, toast cảnh báo khi vượt ngưỡng.
4. **Điều khiển thiết bị** — Switch bật/tắt + Slider 0–100% độ sáng LED qua PWM (LEDC 8-bit, 5kHz). Firmware xử lý 3 dạng payload tương thích nhiều nguồn điều khiển.
5. **Mô phỏng phần cứng** — Sơ đồ Wokwi (`diagram.json`) khớp hoàn toàn với firmware, chạy được trên VS Code hoặc wokwi.com.
6. **Hướng dẫn triển khai đầy đủ** — Từ clone repo, cài VS Code + PlatformIO, cấu hình, build/nạp, Wokwi, Node-RED, đến chạy thực tế.

---

### 7.2. Hạn chế và hướng phát triển tiếp theo

| Hạn chế / Hướng phát triển | Mô tả | Ghi chú |
|---------------------------|--------|---------|
| **Đồng bộ trạng thái LED chưa đầy đủ** | Firmware chưa publish `ledState`/`brightness` trong JSON `iot/env/data`. Hai nhánh đồng bộ UI trong Node-RED chưa nhận dữ liệu từ ESP32. | Cần thêm 2 dòng đọc biến `extern` trong `readAndPublishEnvData()` và thêm vào JSON. |
| **Web server trên ESP32** | Chưa triển khai trang HTML/JS tĩnh chạy trên ESP32 (không có `WebServer`/`AsyncWebServer` trong code). | Tạo thêm handler cho OTA update hoặc trang cấu hình Wi-Fi. |
| **Bảo mật TLS** | Đang dùng `setInsecure()` — bỏ qua xác thực certificate. | Thay bằng `espClient.setCACert()` với certificate của HiveMQ để production-ready. |
| **Lưu trữ dữ liệu dài hạn** | Dữ liệu gauge/chart chỉ hiển thị real-time trên Dashboard; không lưu database, không export CSV. | Có thể thêm node `influxdb`, `mysql`, hoặc `mqtt-persist` vào flow Node-RED. |
| **Mở rộng phần cứng** | Chưa có relay, chưa có cảm biến khác (ánh sáng, khí gas, chuyển động…). | Chỉ bổ sung khi có phần cứng thật và code tương ứng. |
| **Xác thực người dùng Dashboard** | Node-RED Dashboard mặc định không có login. | Bật `adminAuth` hoặc `httpNodeAuth` trong `settings.js`. |
| **OTA Update** | Chưa triển khai cập nhật firmware từ xa qua Wi-Fi. | Có thể dùng `ESPhttpUpdate` hoặc `ArduinoOTA`. |

---

## PHỤ LỤC A — Mã nguồn chương trình vi điều khiển (ESP32)

**Nguồn tham chiếu:** [https://github.com/PhanBaDu/esp32-mqtt](https://github.com/PhanBaDu/esp32-mqtt)

Toàn bộ mã nguồn nằm trong thư mục `src/` và `include/`. Khi nộp báo cáo, thay thế các dòng chứa thông tin nhạy cảm trong `include/config.h` bằng `****` như ví dụ bên dưới:

```cpp
#define MQTT_USER     "****"
#define MQTT_PASS     "****"
```

---

### File cấu hình — `include/config.h`

```cpp
#ifndef CONFIG_H
#define CONFIG_H

// ============ GPIO ============
#define DHT_PIN   15   // DHT22 data pin
#define LED_PIN   2    // LED pin (PWM)

// ============ WIFI ============
#define WIFI_SSID     "****"
#define WIFI_PASSWORD "****"

// ============ MQTT ============
#define MQTT_SERVER   "****"
#define MQTT_PORT     8883
#define MQTT_USER     "****"
#define MQTT_PASS     "****"

#define MQTT_TOPIC_ENV_DATA       "iot/env/data"
#define MQTT_TOPIC_LED_CONTROL    "iot/led/power/set"

// ============ ALERT THRESHOLDS ============
#define THRESHOLD_TEMP   35.0f
#define THRESHOLD_HUMI   65.0f

// ============ TIMINGS ============
#define DHT_INTERVAL_MS   2000
#define MQTT_RETRY_MS     5000

// ============ PWM ============
#define LEDC_CHANNEL     0
#define LEDC_FREQ        5000
#define LEDC_RESOLUTION  8
#define PWM_MAX          255

#endif // CONFIG_H
```

---

### `src/main.cpp`

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "../include/config.h"
#include "network.h"
#include "led.h"
#include "dht.h"

WiFiClientSecure espClient;
PubSubClient mqtt(espClient);

unsigned long lastDHT = 0;
unsigned long lastMQTT = 0;

void setup() {
    Serial.begin(115200);
    delay(500);

    setupLed();
    setupDht();
    connectWiFi();

    espClient.setInsecure();
    mqtt.setServer(MQTT_SERVER, MQTT_PORT);
    mqtt.setCallback(mqttCallback);
    randomSeed(micros());
}

void loop() {
    if (WiFi.status() != WL_CONNECTED) {
        connectWiFi();
    }
    if (!mqtt.connected()) {
        if (millis() - lastMQTT >= MQTT_RETRY_MS) {
            lastMQTT = millis();
            connectMQTT();
        }
    }
    mqtt.loop();

    if (millis() - lastDHT >= DHT_INTERVAL_MS) {
        lastDHT = millis();
        if (mqtt.connected()) {
            readAndPublishEnvData();
        }
    }
}
```

---

### `src/network.cpp`

```cpp
#include "network.h"
#include "../include/config.h"
#include "led.h"

extern WiFiClientSecure espClient;
extern PubSubClient mqtt;

void connectWiFi() {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED)
        delay(500);
}

void connectMQTT() {
    String clientId = "esp32-" + String(random(1000, 9999));
    if (mqtt.connect(clientId.c_str(), MQTT_USER, MQTT_PASS)) {
        mqtt.subscribe(MQTT_TOPIC_LED_CONTROL);
        Serial.println("[MQTT] Connected and subscribed to LED topic");
    }
}

void mqttCallback(char *topic, byte *payload, unsigned int len) {
    mqttCallbackLed(topic, payload, len);
}
```

---

### `src/dht.cpp`

```cpp
#include "dht.h"
#include "network.h"
#include "../include/config.h"
#include <DHTesp.h>

extern float temperature;
extern float humidity;

DHTesp dht;
float temperature = 0;
float humidity = 0;

void setupDht() {
    dht.setup(DHT_PIN, DHTesp::DHT22);
}

void readAndPublishEnvData() {
    TempAndHumidity data = dht.getTempAndHumidity();
    if (dht.getStatus() != DHTesp::ERROR_NONE)
        return;

    temperature = data.temperature;
    humidity = data.humidity;

    bool tempAlert = (temperature > THRESHOLD_TEMP);
    bool humiAlert = (humidity > THRESHOLD_HUMI);

    Serial.printf("Temp:%.1fC  Hum:%.1f%%  [tempAlert:%d][humiAlert:%d]\n",
                  temperature, humidity, tempAlert, humiAlert);
    if (tempAlert)
        Serial.printf("       [ALERT] Nhiet do vuot nguong: %.1fC > %.1fC\n",
                      temperature, THRESHOLD_TEMP);
    if (humiAlert)
        Serial.printf("       [ALERT] Do am vuot nguong: %.1f%% > %.1f%%\n",
                      humidity, THRESHOLD_HUMI);

    char buf[128];
    snprintf(buf, sizeof(buf),
             "{\"temperature\":%.1f,\"humidity\":%.1f,"
             "\"tempAlert\":%s,\"humiAlert\":%s,"
             "\"message\":\"%s%s%s\"}",
             temperature, humidity,
             tempAlert ? "true" : "false",
             humiAlert ? "true" : "false",
             tempAlert ? "Nhiet do cao!" : "",
             (tempAlert && humiAlert) ? " " : "",
             humiAlert ? "Do am cao!" : "");

    mqtt.publish(MQTT_TOPIC_ENV_DATA, buf);
}
```

---

### `src/led.cpp`

```cpp
#include "led.h"
#include "../include/config.h"
#include <PubSubClient.h>
#include <ArduinoJson.h>

extern PubSubClient mqtt;

bool ledState = false;
int brightness = 0;

void setupLed() {
    pinMode(LED_PIN, OUTPUT);
    ledcSetup(LEDC_CHANNEL, LEDC_FREQ, LEDC_RESOLUTION);
    ledcAttachPin(LED_PIN, LEDC_CHANNEL);
    ledcWrite(LEDC_CHANNEL, 0);
}

static void applyBrightness() {
    brightness = constrain(brightness, 0, 100);
    int pwm = map(brightness, 0, 100, 0, PWM_MAX);
    ledcWrite(LEDC_CHANNEL, pwm);
    ledState = (brightness > 0);
    Serial.printf("[LED] brightness: %d%% -> PWM: %d\n", brightness, pwm);
}

void mqttCallbackLed(char *topic, byte *payload, unsigned int len) {
    if (String(topic) != MQTT_TOPIC_LED_CONTROL)
        return;

    String msg;
    for (unsigned int i = 0; i < len; i++)
        msg += (char)payload[i];

    // Nhánh 1: JSON với brightness
    if (msg.startsWith("{")) {
        JsonDocument doc;
        if (!deserializeJson(doc, msg)) {
            if (doc["brightness"].is<JsonVariant>()) {
                brightness = doc["brightness"].as<int>();
                applyBrightness();
            } else if (doc["ledState"].is<JsonVariant>()) {
                brightness = doc["ledState"].as<bool>() ? 100 : 0;
                applyBrightness();
            }
        }
        return;
    }

    // Nhánh 2: số thuần (0-100)
    bool onlyDigits = !msg.isEmpty();
    for (size_t i = 0; i < msg.length(); i++) {
        if (!isdigit((unsigned char)msg[i])) {
            onlyDigits = false;
            break;
        }
    }
    if (onlyDigits) {
        brightness = msg.toInt();
        applyBrightness();
        return;
    }

    // Nhánh 3: chuỗi "true"/"on" hoặc "false"/"off"
    bool on = (msg == "true" || msg == "on");
    if (!on && msg != "false" && msg != "off")
        return;

    brightness = on ? 100 : 0;
    applyBrightness();
}
```

---

### Các file header — `network.h`, `dht.h`, `led.h`

```cpp
// network.h
#ifndef NETWORK_H
#define NETWORK_H
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
extern WiFiClientSecure espClient;
extern PubSubClient mqtt;
void connectWiFi();
void connectMQTT();
void mqttCallback(char *topic, byte *payload, unsigned int len);
#endif

// dht.h
#ifndef DHT_H
#define DHT_H
#include <Arduino.h>
extern float temperature;
extern float humidity;
void setupDht();
void readAndPublishEnvData();
#endif

// led.h
#ifndef LED_H
#define LED_H
#include <Arduino.h>
extern bool ledState;
extern int brightness;
void setupLed();
void mqttCallbackLed(char *topic, byte *payload, unsigned int len);
#endif
```

---

## PHỤ LỤC B — Node-RED Flow (JSON)

**File nguồn:** `docs/node-red.mdx` trong repo — toàn bộ nội dung là mảng JSON export của Node-RED.

**Cách sử dụng:**

1. Mở `docs/node-red.mdx` → `Ctrl+A` → `Ctrl+C`.
2. Trong Node-RED: **☰ → Import → Clipboard → Paste → Import → Deploy**.

**Kiểm tra bảo mật trước khi công bố:** Mở file JSON, tìm node `mqtt-broker`, xóa username/password nếu còn dạng plain text, thay bằng `****` và cấu hình lại trên máy demo.

**Không có mã nguồn web HTML/JS/CSS riêng** — giao diện Dashboard hoàn toàn do **node-red-dashboard** sinh ra từ flow JSON.

*(Chèn ảnh chụp Node-RED editor và Dashboard tại đây.)*

---

## PHỤ LỤC C — Các nội dung bổ sung

- **Ảnh schematic EasyEDA:** *(chèn tại đây nếu giảng viên yêu cầu sơ đồ mạch điện)*.
- **Hướng dẫn vận hành ngắn cho người dùng cuối:** *(bổ sung nếu cần)*.
- **Script Python kiểm tra MQTT (tùy chọn):** *(bổ sung nếu nhóm có dùng thêm `paho-mqtt` để test broker)*.

```bash
# Cài paho-mqtt
pip install paho-mqtt

# Ví dụ subscribe topic iot/env/data
python3 -c "
import paho.mqtt.client as mqtt

def on_message(client, userdata, msg):
    print(f'Topic: {msg.topic} | Payload: {msg.payload.decode()}')

client = mqtt.Client()
client.username_pw_set('****', '****')
client.tls_set()
client.connect('b1c8f2cc5cd4416fb74b671a407dc0ff.s1.eu.hivemq.cloud', 8883)
client.subscribe('iot/env/data')
client.on_message = on_message
client.loop_forever()
"
```

---

*Tài liệu này tổng hợp đầy đủ nội dung thực hiện, luồng hoạt động, hướng dẫn cài đặt và kết quả. Cấu trúc bám theo khung báo cáo chuẩn: Đặt vấn đề → Nội dung thực hiện → Thiết kế mạch → Nguyên lý → Cài đặt → Kết quả → Kết luận → Phụ lục. Người soạn chỉnh định dạng (font, canh lề, số trang) khi chuyển sang Word/Google Docs.*
