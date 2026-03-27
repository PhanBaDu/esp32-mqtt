#include "dht.h"
#include "network.h"
#include "../include/config.h"
#include <DHTesp.h>

extern float temperature;
extern float humidity;

// ============ PRIVATE STATE ============
DHTesp dht;
float temperature = 0;
float humidity = 0;

// ============ SETUP ============
void setupDht()
{
    dht.setup(DHT_PIN, DHTesp::DHT22);
}

// ============ PUBLISH ENV DATA ============
void readAndPublishEnvData()
{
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
