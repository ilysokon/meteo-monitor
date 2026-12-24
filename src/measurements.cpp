#include "measurements.h"
#include <ArduinoJson.h>
const char* const roomNames[4]={"Living room","Bedroom","Babyroom","Outdoor"};
const char* const topics[4]={"meteo/livingroom/measurements","meteo/bedroom/measurements","meteo/babyroom/measurements","meteo/outdoor/measurements"};
void demoMeasurements(Measurements (&m)[4]) {
 const float t[]={19.8,19.4,19.3,0.5}, h[]={57,68,64,78}, c[]={2665,3117,1634,NAN};
 for(int i=0;i<4;i++){m[i].temperature=t[i];m[i].humidity=h[i];m[i].co2=c[i];m[i].quality=i==3?"MODERATE":"POOR";m[i].received=true;m[i].receivedAt=millis();}
 m[0].pressure=775.9;m[0].noise=60;m[3].pm25=76;
}
bool parseMeasurements(const uint8_t* payload,size_t length,Measurements& m){
 JsonDocument d; if(deserializeJson(d,payload,length)||!d.is<JsonObject>())return false;
 Measurements n; n.temperature=d["temperature"]|NAN;n.humidity=d["humidity"]|NAN;n.pressure=d["pressure"]|NAN;n.co2=d["co2"]|NAN;n.noise=d["noise"]|NAN;n.pm25=d["pm25"]|NAN;
 n.quality=d["airQuality"]|"UNKNOWN";n.quality.toUpperCase(); if(n.quality.length()>16)n.quality="UNKNOWN";
 n.received=true;n.receivedAt=millis();m=n;return true;
}
