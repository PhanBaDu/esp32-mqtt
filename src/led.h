#ifndef LED_H
#define LED_H

#include <Arduino.h>

// ============ PUBLIC STATE ============
extern bool ledState;
extern int brightness;

// ============ PUBLIC FUNCTIONS ============
void setupLed();
void mqttCallbackLed(char *topic, byte *payload, unsigned int len);

#endif // LED_H
