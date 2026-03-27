#ifndef NETWORK_H
#define NETWORK_H

#include <WiFiClientSecure.h>
#include <PubSubClient.h>

// ============ PUBLIC OBJECTS ============
extern WiFiClientSecure espClient;
extern PubSubClient mqtt;

// ============ PUBLIC FUNCTIONS ============
void connectWiFi();
void connectMQTT();
void mqttCallback(char *topic, byte *payload, unsigned int len);

#endif // NETWORK_H
