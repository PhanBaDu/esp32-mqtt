#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <DHTesp.h>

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
const char *mqtt_led = "iot/led/power/set"; // nhan lenh LED

// ============ OBJECTS ============
WiFiClientSecure espClient;
PubSubClient mqtt(espClient);
DHTesp dht;

// ============ STATE ============
bool ledState = false;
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

  bool on = (msg == "true" || msg == "1" || msg == "on");
  digitalWrite(LED_PIN, on ? HIGH : LOW);
  ledState = on;
  Serial.println(on ? "LED ON" : "LED OFF");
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
// Payload: {"temperature":28.0,"humidity":65.0}
// Node-RED function:
//   let temp = msg.payload.temperature;
//   let humi = msg.payload.humidity;
void publishData(bool tempAlert, bool humiAlert)
{
  char buf[160];
  snprintf(buf, sizeof(buf),
           "{\"temperature\":%.1f,\"humidity\":%.1f,"
           "\"tempAlert\":%s,\"humiAlert\":%s,"
           "\"ledState\":%s,"
           "\"message\":\"%s%s%s\"}",
           temperature, humidity,
           tempAlert ? "true" : "false",
           humiAlert ? "true" : "false",
           ledState ? "true" : "false",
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
  digitalWrite(LED_PIN, LOW);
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

      Serial.printf("Temp:%.1fC  Hum:%.1f%%  [tempAlert:%d][humiAlert:%d][ledState:%d]\n",
                    temperature, humidity, tempAlert, humiAlert, ledState);
      if (tempAlert)
        Serial.printf("       [ALERT] Nhiet do vuot nguong: %.1fC > %.1fC\n", temperature, THRESHOLD_TEMP);
      if (humiAlert)
        Serial.printf("       [ALERT] Do am vuot nguong: %.1f%% > %.1f%%\n", humidity, THRESHOLD_HUMI);

      if (mqtt.connected())
        publishData(tempAlert, humiAlert);
    }
  }
}
