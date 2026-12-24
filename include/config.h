#pragma once
#if __has_include("secrets.h")
#include "secrets.h"
#else
#define WIFI_SSID ""
#define WIFI_PASSWORD ""
#define MQTT_HOST "192.168.2.82"
#define MQTT_USER ""
#define MQTT_PASSWORD ""
#endif
constexpr bool DEMO_MODE = false;
constexpr int MQTT_PORT = 31883;
constexpr unsigned long STALE_MS = 15UL * 60 * 1000;    
