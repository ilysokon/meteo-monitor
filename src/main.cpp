#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "config.h"
#include "display.h"
#include "dashboard.h"
#ifndef ROOM
#define ROOM 0
#endif
static_assert(ROOM>=0 && ROOM<=4,"Invalid room");
Measurements readings[4];
WiFiClient transport;
PubSubClient mqtt(transport);
bool dirty=true,previousOnline=false;
uint32_t lastWifi=0,lastMqtt=0,lastDraw=0;
void onMessage(char* topic,byte* payload,unsigned int length){for(int i=0;i<4;i++)if(strcmp(topic,topics[i])==0){if(parseMeasurements(payload,length,readings[i]))dirty=true;else Serial.println("Invalid JSON");break;}}
void setup(){Serial.begin(115200);delay(500);Serial.printf("Flash: %u PSRAM: %u\n",ESP.getFlashChipSize(),ESP.getPsramSize());if(!initDisplay()){Serial.println("LCD init failed");while(true)delay(1000);}if(DEMO_MODE)demoMeasurements(readings);else{WiFi.mode(WIFI_STA);WiFi.begin(WIFI_SSID,WIFI_PASSWORD);WiFi.setAutoReconnect(true);mqtt.setServer(MQTT_HOST,MQTT_PORT);mqtt.setCallback(onMessage);mqtt.setBufferSize(1024);mqtt.setSocketTimeout(2);}}
void loop(){uint32_t now=millis();if(!DEMO_MODE){if(WiFi.status()!=WL_CONNECTED){if(mqtt.connected())mqtt.disconnect();if(now-lastWifi>=15000){lastWifi=now;WiFi.reconnect();}}else if(!mqtt.connected()&&now-lastMqtt>=5000){lastMqtt=now;char id[40];snprintf(id,sizeof(id),"meteo-%d-%012llx",ROOM,(unsigned long long)ESP.getEfuseMac());if(mqtt.connect(id,MQTT_USER,MQTT_PASSWORD)){bool ok=ROOM==4?(mqtt.subscribe(topics[0],1)&&mqtt.subscribe(topics[3],1)):mqtt.subscribe(topics[ROOM],1);if(!ok)mqtt.disconnect();}}if(mqtt.connected())mqtt.loop();}bool online=!DEMO_MODE&&WiFi.status()==WL_CONNECTED&&mqtt.connected();if(dirty||online!=previousOnline||(!DEMO_MODE&&now-lastDraw>=30000)){renderDashboard(ROOM,readings,online,DEMO_MODE);dirty=false;previousOnline=online;lastDraw=now;}delay(10);}
