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
