#include <Arduino.h>
#include <WiFi.h>
#include "../include/config.h"
#include "network.h"
#include "led.h"
#include "dht.h"

// ============ PUBLIC OBJECTS ============
WiFiClientSecure espClient;
PubSubClient mqtt(espClient);

// ============ TIMERS ============
unsigned long lastDHT = 0;
unsigned long lastMQTT = 0;

// ============ SETUP ============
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

// ============ LOOP ============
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

    // Read DHT22 every DHT_INTERVAL_MS
    if (millis() - lastDHT >= DHT_INTERVAL_MS) {
        lastDHT = millis();
        if (mqtt.connected()) {
            readAndPublishEnvData();
        }
    }
}
