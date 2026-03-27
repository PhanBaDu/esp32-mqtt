#ifndef CONFIG_H
#define CONFIG_H

// ============ GPIO ============
#define DHT_PIN   15   // DHT22 data pin
#define LED_PIN   2    // LED pin (PWM)

// ============ WIFI ============
#define WIFI_SSID     "Wokwi-GUEST"
#define WIFI_PASSWORD ""

// ============ MQTT ============
#define MQTT_SERVER   "b1c8f2cc5cd4416fb74b671a407dc0ff.s1.eu.hivemq.cloud"
#define MQTT_PORT     8883
#define MQTT_USER     "hivemq.webclient.1774528740272"
#define MQTT_PASS     "&SG7@O0px!A3Iju6w%aD"

#define MQTT_TOPIC_ENV_DATA       "iot/env/data"    // ESP -> Node-RED: temp + hum + alerts
#define MQTT_TOPIC_LED_CONTROL    "iot/led/power/set"  // Node-RED -> ESP: LED commands

// ============ ALERT THRESHOLDS ============
#define THRESHOLD_TEMP   35.0f   // °C
#define THRESHOLD_HUMI   65.0f   // %

// ============ TIMINGS ============
#define DHT_INTERVAL_MS   2000   // read DHT22 every 2 seconds
#define MQTT_RETRY_MS     5000   // reconnect MQTT every 5 seconds if disconnected

// ============ PWM ============
#define LEDC_CHANNEL     0       // LEDC PWM channel
#define LEDC_FREQ        5000    // PWM frequency (Hz)
#define LEDC_RESOLUTION  8       // PWM resolution (bits → 0-255)
#define PWM_MAX          255

#endif // CONFIG_H
