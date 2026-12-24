#pragma once
#include <Arduino.h>
struct Measurements {
 float temperature=NAN, humidity=NAN, pressure=NAN, co2=NAN, noise=NAN, pm25=NAN;
 String quality="UNKNOWN";
 bool received=false;
 uint32_t receivedAt=0;
};
extern const char* const roomNames[4];
extern const char* const topics[4];
void demoMeasurements(Measurements (&m)[4]);
bool updateMeasurement(
    const char* measurement,
    const uint8_t* payload,
    size_t length,
    Measurements& m
);
