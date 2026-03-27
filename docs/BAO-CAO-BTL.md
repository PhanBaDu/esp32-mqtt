# BÁO CÁO BÀI TẬP LỚN (NHÓM)  
## Hệ thống giám sát môi trường và điều khiển thiết bị qua MQTT (ESP32 + Node-RED)

> **Bảo mật:** Trong bản in/PDF nộp giảng viên, thay **MQTT_USER**, **MQTT_PASS** (và mật khẩu trong node broker Node-RED nếu có) bằng `****`. Không đưa file `config.h` chứa mật khẩu thật vào phụ lục công khai.

**Mã nguồn tham chiếu:** [https://github.com/PhanBaDu/esp32-mqtt](https://github.com/PhanBaDu/esp32-mqtt)

---

## 1. Đặt vấn đề

Internet of Things (IoT) cho phép thu thập dữ liệu từ cảm biến và điều khiển thiết bị từ xa qua mạng. Nhu cầu giám sát nhiệt độ–độ ẩm, cảnh báo khi vượt ngưỡng và điều khiển đèn (bật/tắt, điều chỉnh độ sáng) từ giao diện trình duyệt là thực tế trong phòng lab, kho hoặc không gian nhỏ.

Đề tài triển khai mô hình IoT gồm **thiết bị đầu cuối ESP32 + cảm biến DHT22**, **broker MQTT HiveMQ Cloud**, và **giao diện Node-RED Dashboard** để hiển thị, cảnh báo và gửi lệnh điều khiển. **Không** dùng web server chạy trên ESP32 trong phiên bản hiện tại.

---

## 2. Nội dung đề tài

### 2.a. Các nội dung thực hiện

Hệ thống bám theo mô hình IoT ba thành phần:

1. **Thiết bị phần cứng:** Vi điều khiển **ESP32**, cảm biến **DHT22**, **LED** và **điện trở 330 Ω** (mô phỏng trên **Wokwi** theo `diagram.json` trong repo).
2. **MQTT Broker:** **HiveMQ Cloud**, cổng **8883** (TLS).
3. **Giao diện giám sát–điều khiển:** **Node-RED** + palette **node-red-dashboard** (gauge, biểu đồ, switch, slider, toast).

---

#### **1. Thu thập dữ liệu môi trường**

- Dùng cảm biến **DHT22** đo **nhiệt độ (°C)** và **độ ẩm (%)**.
- DHT22 nối với **ESP32**; firmware đọc định kỳ (`DHT_INTERVAL_MS` trong `include/config.h`), xử lý sơ bộ (so sánh ngưỡng, tạo cờ cảnh báo và chuỗi thông điệp), rồi đóng gói **JSON** gửi lên MQTT.

**Định dạng JSON thực tế do firmware publish** (topic `iot/env/data`, hàm `readAndPublishEnvData()` trong `src/dht.cpp`):

```json
{
  "temperature": 28.0,
  "humidity": 65.0,
  "tempAlert": false,
  "humiAlert": false,
  "message": ""
}
```

- Khi vượt ngưỡng, `tempAlert` / `humiAlert` là `true` và `message` chứa nội dung cảnh báo tiếng Việt (ghép từ firmware).
- **Lưu ý đối chiếu với flow Node-RED:** Trong repo, flow import (`docs/node-red.mdx`) tách payload thành **5 nhánh**, trong đó có nhánh đồng bộ `ledState` và `brightness`. **Firmware hiện tại không gửi hai trường này** trong JSON môi trường; các nhánh đó chỉ có tác dụng nếu sau này bổ sung publish thêm `ledState` và `brightness` từ ESP (mục **7** dưới đây nói rõ).

---

#### **2. Truyền dữ liệu qua MQTT (HiveMQ)**

| Thông số | Giá trị / mô tả |
|----------|-----------------|
| Broker | HiveMQ Cloud (hostname cấu hình trong `MQTT_SERVER` — báo cáo có thể che một phần nếu giảng viên yêu cầu) |
| Cổng | **8883**, dùng **TLS** (`WiFiClientSecure` + `PubSubClient` trên ESP32) |
| **Gửi dữ liệu môi trường** | Topic: **`iot/env/data`** — ESP32 **publish** |
| **Điều khiển đèn** | Topic: **`iot/led/power/set`** — ESP32 **subscribe**; Node-RED **publish** |

**Vai trò ESP32:**

- **Publisher:** gửi JSON cảm biến lên `iot/env/data`.
- **Subscriber:** nhận lệnh LED trên `iot/led/power/set`.

---

#### **3. Xử lý dữ liệu bằng Node-RED**

- **Nhận** message từ MQTT, **parse** JSON, **hiển thị** lên Dashboard.

**Luồng xử lý chính:**

1. Node **`mqtt in`** subscribe topic **`iot/env/data`**.
2. Dữ liệu vào node function **`HandleData`**: nếu `msg.payload` là chuỗi thì `JSON.parse`, sau đó **tách thành 5 đầu ra** (cùng một object payload cho từng nhánh): nhiệt độ, độ ẩm, cảnh báo, trạng thái LED, độ sáng.
3. Các nhánh nối tiếp các node `function` chuyên biệt (`temperature`, `humidity`, `alert`, …) rồi tới gauge/chart/toast/slider/switch tùy nhánh.

---

#### **4. Hiển thị dữ liệu (Dashboard)**

Giao diện **Node-RED Dashboard** (tab **Trang Chủ**, các nhóm **Nhiệt Độ**, **Độ Ẩm**, **Đèn**):

- **Nhiệt độ:** **Gauge** (giá trị hiện tại) + **biểu đồ đường** theo thời gian.
- **Độ ẩm:** **Gauge** (%) + **biểu đồ** thời gian thực.

---

#### **5. Cảnh báo môi trường**

- Khi nhiệt độ hoặc độ ẩm **vượt ngưỡng** (so sánh trên ESP32, cờ trong JSON), nhánh **alert** trong Node-RED kiểm tra và gửi nội dung thông báo.

Logic node function **`alert`** (tóm tắt):

```javascript
if (msg.payload.tempAlert || msg.payload.humiAlert) {
    msg.payload = msg.payload.message;
    return msg;
}
return null;
```

- Khi có cảnh báo: hiển thị **toast** (node **ui_toast**), nội dung lấy từ trường **`message`** trong JSON.

---

#### **6. Điều khiển đèn từ xa**

Người dùng điều khiển qua Dashboard:

**Bật / tắt đèn**

- Dùng node **`ui_switch`**.
- Sau khi định dạng (function **Format LED State**), payload gửi đi dạng JSON, ví dụ:

```json
{ "ledState": true }
```

**Điều chỉnh độ sáng**

- Dùng **`ui_slider`**, giá trị **0 → 100 (%)**.
- Function **Set LED State Payload** đóng gói, ví dụ:

```json
{ "brightness": 70 }
```

**MQTT:** toàn bộ lệnh điều khiển được **publish** lên topic **`iot/led/power/set`** (QoS theo cấu hình flow, thường 1).

**Phía ESP32** (`mqttCallbackLed` trong `src/led.cpp`): nhận đúng topic, hỗ trợ JSON (`brightness` ưu tiên hơn `ledState`), chuỗi số thuần (0–100), hoặc chuỗi `"true"/"on"`, `"false"/"off"`.

---

#### **7. Đồng bộ trạng thái thiết bị**

- **Mục tiêu thiết kế flow:** Đồng bộ hiển thị **switch / slider** trên Dashboard với trạng thái LED thực tế khi payload môi trường có thêm **`ledState`** và **`brightness`**.
- **Thực tế firmware trong repo:** JSON publish lên `iot/env/data` **chỉ** gồm `temperature`, `humidity`, `tempAlert`, `humiAlert`, `message`. Do đó **hai nhánh đồng bộ UI từ telemetry chưa nhận dữ liệu từ ESP**; giao diện phản ánh chủ yếu thao tác người dùng gửi xuống qua `iot/led/power/set`.
- **Hướng phát triển (ghi vào mục kết luận / chưa thực hiện):** mở rộng `readAndPublishEnvData()` để thêm `ledState` và `brightness` (đọc biến toàn cục đã cập nhật trong `led.cpp`) vào cùng JSON — khi đó flow Node-RED hiện tại sẽ đồng bộ đầy đủ.

---

### 2.b. Thiết kế mạch IoT

Hệ thống được **thiết kế và mô phỏng trên Wokwi** (file **`diagram.json`** ở thư mục gốc repo [esp32-mqtt](https://github.com/PhanBaDu/esp32-mqtt)).

**1. Thành phần phần cứng**

| Thành phần | Ghi chú |
|-------------|---------|
| ESP32 DevKit (board-esp32-devkit-c-v4 trong Wokwi) | Vi điều khiển chính |
| Cảm biến DHT22 | Đo nhiệt độ & độ ẩm |
| LED | Hiển thị / PWM |
| Điện trở 330 Ω | Hạn dòng cho LED |

**2. Kết nối phần cứng**

| Thiết bị | Chân | Nối tới ESP32 |
|----------|------|----------------|
| DHT22 | VCC | **3.3 V** |
| DHT22 | GND | **GND** |
| DHT22 | DATA | **GPIO 15** (trùng `DHT_PIN` trong `include/config.h`) |
| LED | Anode | **GPIO 2** qua điện trở **330 Ω** (trùng `LED_PIN`) |
| LED | Cathode | **GND** |

---

### 2.c. Nguyên lý hoạt động

- ESP32 **đọc** DHT22 trên GPIO 15.
- ESP32 **gửi** JSON lên **MQTT Broker** (HiveMQ), topic `iot/env/data`.
- **Node-RED** nhận message, **parse**, **hiển thị** gauge/chart và **toast** cảnh báo.
- Người dùng **điều khiển đèn** từ Dashboard → **publish** lên `iot/led/power/set`.
- ESP32 **nhận lệnh** → điều chỉnh **PWM** trên GPIO 2 → độ sáng LED thay đổi.

---

### 2.d. Sơ đồ hoạt động hệ thống

```text
[DHT22] ──đọc──► [ESP32] ──publish iot/env/data──► [MQTT (HiveMQ)] ──► [Node-RED Dashboard]
                                                                              │
                        Điều khiển LED ◄── publish iot/led/power/set ◄──────┘
                              │
                              ▼
                        [MQTT (HiveMQ)] ──► [ESP32] ──PWM──► [LED]
```

---

### 2.e. Logic từng hàm (firmware — tóm tắt, không dán full code vào thân báo cáo)

| File | Hàm | Logic |
|------|-----|--------|
| `main.cpp` | `setup()` | Serial, LED, DHT, Wi-Fi, TLS client `setInsecure()`, cấu hình MQTT server/callback |
| `main.cpp` | `loop()` | Duy trì Wi-Fi, reconnect MQTT, `mqtt.loop()`, định kỳ gọi `readAndPublishEnvData()` |
| `network.cpp` | `connectWiFi()` / `connectMQTT()` | Kết nối Wi-Fi; kết nối MQTT + subscribe `MQTT_TOPIC_LED_CONTROL` |
| `network.cpp` | `mqttCallback()` | Chuyển tiếp sang `mqttCallbackLed` |
| `dht.cpp` | `setupDht()` / `readAndPublishEnvData()` | Cấu hình DHT22; đọc, tính cảnh báo, `mqtt.publish` JSON |
| `led.cpp` | `setupLed()`, `applyBrightness()`, `mqttCallbackLed()` | PWM LEDC; xử lý payload điều khiển |

**Mã đầy đủ:** xem thư mục `src/`, `include/config.h` trên GitHub hoặc **Phụ lục A**.

---

## 3. Cài đặt hệ thống (hướng dẫn từng bước)

Phần này mô tả cách **clone repo**, cài **VS Code + PlatformIO**, build/nạp **ESP32**, chạy **Wokwi** (tuỳ chọn), cài **Node-RED** và **import flow** — làm theo lần lượt có thể chạy được hệ thống.

### 3.1. Cài Visual Studio Code

1. Tải VS Code từ [https://code.visualstudio.com/](https://code.visualstudio.com/) (bản phù hợp Windows / macOS / Linux).
2. Cài đặt và mở VS Code.

### 3.2. Cài extension PlatformIO IDE

1. Trong VS Code, mở **Extensions** (Ctrl+Shift+X / Cmd+Shift+X).
2. Tìm **PlatformIO IDE** (publisher: PlatformIO).
3. Bấm **Install** và chờ cài xong (PlatformIO sẽ tải toolchain ESP32 khi build lần đầu — cần mạng ổn định).

**Thiết lập khuyến nghị**

- Mở **Settings**, tìm `platformio-ide`, bật tích hợp Serial Monitor nếu cần.
- Cắm board ESP32 qua USB; cài **driver CP210x** hoặc **CH340** tùy chip trên mạch (nếu máy không nhận COM port).

### 3.3. (Tuỳ chọn) Extension Wokwi cho VS Code

1. Trong **Extensions**, tìm **Wokwi** (mô phỏng phần cứng).
2. Cài extension; làm theo hướng dẫn trên [wokwi.com](https://wokwi.com) để kích hoạt (nếu extension yêu cầu license miễn phí cho học tập).

Repo đã có **`wokwi.toml`** trỏ tới file firmware sau khi build (xem mục 3.7).

### 3.4. Clone repository mã nguồn

Mở **Terminal** (hoặc Git Bash trên Windows):

```bash
git clone https://github.com/PhanBaDu/esp32-mqtt.git
cd esp32-mqtt
```

**Mở project trong VS Code**

- **File → Open Folder…** → chọn thư mục `esp32-mqtt`, **hoặc**
- Nếu có file **`ecosystem.code-workspace`**: **File → Open Workspace from File…** → chọn file đó.

**Cấu trúc thư mục chính (liên quan cài đặt)**

| Đường dẫn | Nội dung |
|-----------|----------|
| `platformio.ini` | Board `esp32dev`, framework Arduino, thư viện PubSubClient, DHTesp, ArduinoJson |
| `include/config.h` | Wi-Fi, MQTT, topic, GPIO, ngưỡng, thời gian — **file bạn phải chỉnh** |
| `src/` | `main.cpp`, `network.cpp`, `dht.cpp`, `led.cpp` và file `.h` |
| `diagram.json` | Sơ đồ mạch Wokwi (đã có sẵn, **không** cần tạo mới trừ khi bạn sửa mạch) |
| `wokwi.toml` | Cấu hình Wokwi trỏ `firmware.bin` sau build |
| `docs/node-red.mdx` | **Toàn bộ nội dung** là một mảng JSON export của Node-RED (dùng để Import) |

**Lưu ý:** Không cần “dán diagram vào file khác” — `diagram.json` đã đúng vị trí gốc project; Wokwi/PlatformIO đọc từ đó.

### 3.5. Cấu hình `include/config.h`

1. Mở file **`include/config.h`**.
2. Điền **Wi-Fi** thật của bạn:

   - `WIFI_SSID`, `WIFI_PASSWORD` (có thể giữ mạng Wokwi-GUEST khi chỉ chạy giả lập Wi-Fi đặc thù — với board thật cần SSID/password đúng).

3. Điền **MQTT** trùng với HiveMQ Cloud của nhóm:

   - `MQTT_SERVER`, `MQTT_PORT` (8883),
   - `MQTT_USER`, `MQTT_PASS` — trong báo cáo in ra ghi `****`.

4. Kiểm tra topic (mặc định đã khớp flow Node-RED):

   - `MQTT_TOPIC_ENV_DATA` = `iot/env/data`
   - `MQTT_TOPIC_LED_CONTROL` = `iot/led/power/set`

5. GPIO đã khớp `diagram.json`: `DHT_PIN` 15, `LED_PIN` 2.

**Không commit** `config.h` chứa mật khẩu lên Git công khai (nên dùng `.gitignore` hoặc biến môi trường nếu sau này refactor — hiện repo có thể đang chứa secret; cần xoay mật khẩu broker nếu đã lộ).

### 3.6. Build, nạp firmware và Serial Monitor (PlatformIO)

Trong VS Code, mở **PlatformIO** (biểu tượng đầu dò bên thanh trái) hoặc dùng thanh trạng thái dưới cùng.

1. **Build:** chọn mục **Project Tasks → esp32dev → General → Build** (hoặc biểu tượng ✓).  
   - Tương đương CLI: mở terminal tại thư mục project, chạy `pio run` (nếu đã thêm PlatformIO vào PATH).

2. **Upload:** **Upload** (mũi tên lên) — nạp vào ESP32 qua USB.

3. **Monitor:** **Monitor** — mở serial 115200 baud (trùng `monitor_speed` trong `platformio.ini`).

Sau khi build thành công, file firmware nằm tại:

- `.pio/build/esp32dev/firmware.bin`

### 3.7. Chạy mô phỏng Wokwi với project này

1. **Build** project trước (`firmware.bin` phải tồn tại).
2. File **`wokwi.toml`** đã khai báo:

   - `firmware = ".pio/build/esp32dev/firmware.bin"`
   - `elf = ".pio/build/esp32dev/firmware.elf"`

3. Mở mô phỏng bằng extension Wokwi trong VS Code (hoặc đẩy project lên [wokwi.com](https://wokwi.com) nếu bạn import repo — khi đó cần đảm bảo `diagram.json` và `wokwi.toml` được nhận diện theo hướng dẫn Wokwi).

**Không cần tạo file diagram mới:** chỉnh sửa **`diagram.json`** nếu bạn đổi linh kiện hoặc chân GPIO (khi đó đồng bộ lại `config.h`).

### 3.8. Cài Node.js và Node-RED

Node-RED chạy trên **Node.js** (không bắt buộc Python cho luồng chính).

1. Cài **Node.js LTS** từ [https://nodejs.org/](https://nodejs.org/).
2. Mở terminal, cài Node-RED toàn cục:

   ```bash
   npm install -g --unsafe-perm node-red
   ```

3. Chạy Node-RED:

   ```bash
   node-red
   ```

4. Mở trình duyệt tại địa chỉ mặc định **http://127.0.0.1:1880** (hoặc cổng terminal in ra).

### 3.9. Cài palette node-red-dashboard

1. Trong giao diện Node-RED: menu góc phải **☰ → Manage palette → Install**.
2. Tìm **`node-red-dashboard`**, cài đặt.
3. Deploy lại flow sau khi cài (nút **Deploy**).

Phiên bản flow trong repo tương thích **Dashboard 3.x** (ví dụ 3.6.x trong export).

### 3.10. Import flow từ repo (file `docs/node-red.mdx`)

1. Mở file **`docs/node-red.mdx`** trong VS Code hoặc editor text.
2. **Chọn toàn bộ nội dung** (Ctrl+A / Cmd+A) — file này là **một mảng JSON** bắt đầu bằng `[{` và kết thúc bằng `}]`.
3. **Copy** (Ctrl+C / Cmd+C).
4. Trong Node-RED: menu **☰ → Import**.
5. Dán vào ô **Clipboard**, bấm **Import**.
6. Bấm **Deploy**.

**Cấu hình broker MQTT trong flow**

1. Mở node **mqtt-broker** (tên có thể là **MQTT**) trong flow vừa import.
2. Nhập **Host**, **Port 8883**, bật **TLS**, username/password HiveMQ (trùng ESP32 — trong báo cáo che bằng `****`).
3. Deploy lại.

**Không có bước “dán code vào file” cho Node-RED** ngoài import JSON; toàn bộ node và function nằm trong file export.

### 3.11. Mở Dashboard

- Trong editor Node-RED, sau khi deploy, bấm nút **Dashboard** (hoặc truy cập URL dạng `http://127.0.0.1:1880/ui` tùy phiên bản).
- Tab **Trang Chủ** hiển thị gauge, biểu đồ, switch, slider.

### 3.12. (Tuỳ chọn) Python chỉ để kiểm tra MQTT

Nếu nhóm muốn script thử publish/subscribe (không bắt buộc):

```bash
uv pip install paho-mqtt
```

Sau đó viết script nhỏ subscribe `iot/env/data` hoặc publish `iot/led/power/set` — chỉ dùng để debug, không thay Node-RED.

---

## 4. Kết quả thực hiện

*(Chèn ảnh chụp màn hình — mỗi ảnh có chú thích.)*

| STT | Nội dung | Gợi ý mô tả flow |
|-----|----------|------------------|
| 1 | Wokwi hoặc ảnh mạch thật | GPIO 15 (DHT), GPIO 2 + điện trở (LED) |
| 2 | Serial Monitor | Log nhiệt độ, độ ẩm, trạng thái MQTT |
| 3 | Node-RED editor | Luồng `mqtt in` → `HandleData` → các nhánh |
| 4 | Dashboard | Gauge, chart; toast khi vượt ngưỡng; switch/slider điều khiển LED |

**Phân tích nhanh theo kịch bản**

- **Giám sát:** ESP → `iot/env/data` → Dashboard cập nhật.
- **Cảnh báo:** `tempAlert`/`humiAlert` → toast + `message`.
- **Điều khiển:** Switch/slider → `iot/led/power/set` → ESP → PWM LED.

---

## 5. Kết luận và hướng phát triển

### 5.1. Đã đạt được

- Thu thập nhiệt độ–độ ẩm DHT22, publish JSON có cảnh báo qua HiveMQ.
- Hiển thị và biểu đồ hóa trên Node-RED Dashboard; toast cảnh báo.
- Điều khiển LED từ xa qua MQTT (JSON / số / chuỗi).
- Mô phỏng mạch Wokwi khớp `diagram.json` và `config.h`.

### 5.2. Chưa thực hiện / việc chưa làm (ghi là hướng phát triển)

- **Đồng bộ đầy đủ** switch/slider từ telemetry: chưa publish `ledState`/`brightness` trong JSON `iot/env/data`.
- Web server trên ESP32 (HTML tĩnh riêng).
- Xác thực chứng chỉ TLS đầy đủ (đang `setInsecure()`).
- Lưu trữ dữ liệu dài hạn (database, file).
- Mở rộng phần cứng khác (relay, cảm biến bổ sung) khi chưa có trong mạch hiện tại.

---

## PHỤ LỤC A — Mã nguồn chương trình vi điều khiển (Arduino / ESP32)

Đính kèm hoặc trích từ repo: [https://github.com/PhanBaDu/esp32-mqtt](https://github.com/PhanBaDu/esp32-mqtt)

- Thư mục **`src/`**: `main.cpp`, `network.cpp`, `dht.cpp`, `led.cpp`, `*.h`
- **`include/config.h`**: bản nộp giảng viên thay user/pass MQTT bằng `****`

---

## PHỤ LỤC B — Node-RED (JSON) và Dashboard

- File export đồng nhất với nội dung **`docs/node-red.mdx`** trong repo (copy nguyên mảng JSON).
- Hoặc export lại từ Node-RED (**Menu → Export**) sau chỉnh sửa; đính kèm file `.json`.
- Trước khi công bố: rà soát node **mqtt-broker** không lộ mật khẩu thật.

**Không có mã nguồn web HTML/JS/CSS tách riêng** — giao diện do **node-red-dashboard** tạo.

---

## PHỤ LỤC C — Nội dung khác (nếu có)

- Ảnh schematic EasyEDA (nếu giảng viên yêu cầu).
- Hướng dẫn vận hành ngắn cho người dùng.

---

*Tài liệu bám sát mẫu báo cáo (nội dung thực hiện, MQTT, Node-RED, Dashboard, cảnh báo, điều khiển, đồng bộ, mạch, nguyên lý, sơ đồ) và bổ sung hướng dẫn cài đặt đầy đủ kèm repo GitHub. Khi chuyển sang Word/Google Docs, chỉnh lại định dạng heading và đếm trang (10–25 trang chính, phụ lục không tính).*
