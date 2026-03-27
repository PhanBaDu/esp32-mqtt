#ifndef DHT_H
#define DHT_H

#include <Arduino.h>

// ============ PUBLIC STATE ============
extern float temperature;
extern float humidity;

// ============ PUBLIC FUNCTIONS ============
void setupDht();
void readAndPublishEnvData();

#endif // DHT_H
