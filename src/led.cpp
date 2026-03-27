#include "led.h"
#include "../include/config.h"
#include <PubSubClient.h>
#include <ArduinoJson.h>

extern PubSubClient mqtt;

// ============ PRIVATE STATE ============
bool ledState = false;
int brightness = 0;

// ============ SETUP ============
void setupLed() {
    pinMode(LED_PIN, OUTPUT);
    ledcSetup(LEDC_CHANNEL, LEDC_FREQ, LEDC_RESOLUTION);
    ledcAttachPin(LED_PIN, LEDC_CHANNEL);
    ledcWrite(LEDC_CHANNEL, 0);
}

// ============ APPLY PWM ============
static void applyBrightness() {
    brightness = constrain(brightness, 0, 100);
    int pwm = map(brightness, 0, 100, 0, PWM_MAX);
    ledcWrite(LEDC_CHANNEL, pwm);
    ledState = (brightness > 0);
    Serial.printf("[LED] brightness: %d%% -> PWM: %d\n", brightness, pwm);
}

// ============ MQTT CALLBACK ============
void mqttCallbackLed(char *topic, byte *payload, unsigned int len) {
    if (String(topic) != MQTT_TOPIC_LED_CONTROL)
        return;

    String msg;
    for (unsigned int i = 0; i < len; i++)
        msg += (char)payload[i];

    // JSON payload: {"brightness":70} or {"ledState":true} or {"ledState":true,"brightness":51}
    // When brightness is present → ignore ledState; only ledState → toggle on/off
    if (msg.startsWith("{")) {
        JsonDocument doc;
        if (!deserializeJson(doc, msg)) {
            if (doc["brightness"].is<JsonVariant>()) {
                brightness = doc["brightness"].as<int>();
                applyBrightness();
            } else if (doc["ledState"].is<JsonVariant>()) {
                if (doc["ledState"].as<bool>()) {
                    brightness = 100;
                    applyBrightness();
                    Serial.println("[LED] ON (ledState=true, full)");
                } else {
                    brightness = 0;
                    applyBrightness();
                    Serial.println("[LED] OFF (ledState=false)");
                }
            }
        }
        return;
    }

    // Plain number 0-100 → direct brightness (slider raw value)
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

    // Plain text: "true"/"on" or "false"/"off"
    bool on = (msg == "true" || msg == "on");
    if (!on && msg != "false" && msg != "off")
        return;

    brightness = on ? 100 : 0;
    applyBrightness();
    Serial.println(on ? "[LED] ON" : "[LED] OFF");
}
