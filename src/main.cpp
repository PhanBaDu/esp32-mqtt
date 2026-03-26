#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <DHTesp.h>
#include <ArduinoJson.h>

// ============ GPIO ============
#define DHT_PIN 15 // DHT22 data
#define LED_PIN 2  // LED

// ============ WIFI ============
const char *ssid = "Wokwi-GUEST";
const char *password = "";

// ============ MQTT ============
const char *mqtt_server = "b1c8f2cc5cd4416fb74b671a407dc0ff.s1.eu.hivemq.cloud";
const int mqtt_port = 8883;
const char *mqtt_user = "hivemq.webclient.1774528740272";
const char *mqtt_pass = "&SG7@O0px!A3Iju6w%aD";
const char *mqtt_topic = "iot/env/data";    // gui temp + hum + alert
const char *mqtt_led = "iot/led/power/set";    // nhan lenh LED
const char *mqtt_led_status = "iot/led/status"; // gui trang thai LED ve Node-RED

// ============ OBJECTS ============
WiFiClientSecure espClient;
PubSubClient mqtt(espClient);
DHTesp dht;

// ============ STATE ============
bool ledState = false;
int brightness = 0;
int lastBrightnessSent = -1; // gui status LED chi khi thay doi
float temperature = 0;
float humidity = 0;

// cac nguong canh bao
const float THRESHOLD_TEMP = 35.0;
const float THRESHOLD_HUMI = 65.0;

// ============ TIMERS ============
unsigned long lastDHT = 0;
unsigned long lastMQTT = 0;

// ============ MQTT: nhan lenh LED ============
void mqttCallback(char *topic, byte *payload, unsigned int len)
{
  if (String(topic) != mqtt_led)
    return;

  String msg;
  for (unsigned int i = 0; i < len; i++)
    msg += (char)payload[i];

  // JSON: {"brightness":70} hoac {"ledState":true} hoac {"ledState":true,"brightness":51}
  // Chi dung ledState khi khong co brightness; co brightness -> bo qua ledState
  if (msg.startsWith("{")) {
    DynamicJsonDocument doc(128);
    DeserializationError err = deserializeJson(doc, msg);
    if (!err) {
      const bool hasBri = doc.containsKey("brightness");

      if (hasBri) {
        // Co brightness -> uu tien hoan toan, bo qua ledState
        brightness = doc["brightness"].as<int>();
        if (brightness < 0)
          brightness = 0;
        if (brightness > 100)
          brightness = 100;
        const int pwm = map(brightness, 0, 100, 0, 255);
        ledcWrite(0, pwm);
        ledState = (brightness > 0);
        Serial.printf("[LED] brightness: %d%% -> PWM: %d\n", brightness, pwm);
      } else if (doc.containsKey("ledState")) {
        // Khong co brightness -> chi dung ledState
        if (doc["ledState"].as<bool>()) {
          brightness = 100;
          ledcWrite(0, 255);
          ledState = true;
          Serial.println("[LED] ON (ledState=true, full)");
        } else {
          brightness = 0;
          ledcWrite(0, 0);
          ledState = false;
          Serial.println("[LED] OFF (ledState=false)");
        }
      }
    }
    return;
  }

  // Chuoi chi co chu so 0-100: do sang (slider gui "51")
  {
    bool onlyDigits = msg.length() > 0;
    for (unsigned int i = 0; i < msg.length(); i++) {
      if (!isdigit((unsigned char)msg[i])) {
        onlyDigits = false;
        break;
      }
    }
    if (onlyDigits) {
      brightness = msg.toInt();
      if (brightness < 0)
        brightness = 0;
      if (brightness > 100)
        brightness = 100;
      const int pwm = map(brightness, 0, 100, 0, 255);
      ledcWrite(0, pwm);
      ledState = (brightness > 0);
      Serial.printf("[LED] brightness (raw): %d%% -> PWM: %d\n", brightness, pwm);
      return;
    }
  }

  // Plain text: "true"/"false"/"on"/"off" (khong dung "1"/"0" de tranh nham voi %)
  bool on = (msg == "true" || msg == "on");
  if (!on && msg != "false" && msg != "off")
    return;

  brightness = on ? 100 : 0;
  ledcWrite(0, on ? 255 : 0);
  ledState = on;
  Serial.println(on ? "[LED] ON" : "[LED] OFF");
}

// ============ KET NOI WIFI ============
void connectWiFi()
{
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
    delay(500);
}

// ============ KET NOI MQTT ============
void connectMQTT()
{
  String clientId = "esp32-" + String(random(1000, 9999));
  if (mqtt.connect(clientId.c_str(), mqtt_user, mqtt_pass))
  {
    mqtt.subscribe(mqtt_led);
  }
}

// ============ GUI DU LIEU SANG NODE-RED ============
// Topic: iot/env/data
// Payload: {"temperature":28.0,"humidity":65.0,"tempAlert":false,"humiAlert":true,"message":"Do am cao!"}
// Node-RED function:
//   let temp  = msg.payload.temperature;
//   let humi  = msg.payload.humidity;
//   let tAlert = msg.payload.tempAlert;
//   let hAlert = msg.payload.humiAlert;
// NOTE: brightness/ledState KHONG gui trong topic nay vi no chi la trang thai noi bo,
//       gui trong topic rieng de tranh slider bi reset moi 5s.
void publishData(bool tempAlert, bool humiAlert)
{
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
  mqtt.publish(mqtt_topic, buf);
}

// ============ SETUP ============
void setup()
{
  Serial.begin(115200);
  delay(500);

  pinMode(LED_PIN, OUTPUT);
  ledcSetup(0, 5000, 8);
  ledcAttachPin(LED_PIN, 0);
  ledcWrite(0, 0);
  dht.setup(DHT_PIN, DHTesp::DHT22);

  connectWiFi();

  espClient.setInsecure();
  mqtt.setServer(mqtt_server, mqtt_port);
  mqtt.setCallback(mqttCallback);
  randomSeed(micros());
}

// ============ LOOP ============
void loop()
{
  if (WiFi.status() != WL_CONNECTED)
    connectWiFi();

  if (!mqtt.connected())
  {
    if (millis() - lastMQTT > 5000)
    {
      lastMQTT = millis();
      connectMQTT();
    }
  }
  mqtt.loop();

  // Doc DHT22 moi 2s
  if (millis() - lastDHT >= 2000)
  {
    lastDHT = millis();
    TempAndHumidity data = dht.getTempAndHumidity();

    if (dht.getStatus() == DHTesp::ERROR_NONE)
    {
      temperature = data.temperature;
      humidity = data.humidity;

      bool tempAlert = (temperature > THRESHOLD_TEMP);
      bool humiAlert = (humidity > THRESHOLD_HUMI);

      Serial.printf("Temp:%.1fC  Hum:%.1f%%  [tempAlert:%d][humiAlert:%d][ledState:%d][brightness:%d]\n",
                    temperature, humidity, tempAlert, humiAlert, ledState, brightness);
      if (tempAlert)
        Serial.printf("       [ALERT] Nhiet do vuot nguong: %.1fC > %.1fC\n", temperature, THRESHOLD_TEMP);
      if (humiAlert)
        Serial.printf("       [ALERT] Do am vuot nguong: %.1f%% > %.1f%%\n", humidity, THRESHOLD_HUMI);

      if (mqtt.connected())
        publishData(tempAlert, humiAlert);
    }
  }
}
