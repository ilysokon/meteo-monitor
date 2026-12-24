
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

#include "config.h"
#include "display.h"
#include "dashboard.h"
#include "measurements.h"

#ifndef ROOM
#define ROOM 0
#endif

static_assert(ROOM >= 0 && ROOM <= 4, "Invalid room");

Measurements readings[4];

WiFiClient transport;
PubSubClient mqtt(transport);

bool dirty = true;
bool previousOnline = false;

uint32_t lastWifi = 0;
uint32_t lastMqtt = 0;
uint32_t lastDraw = 0;
uint32_t lastDebug = 0;

// --------------------------------------------------
// MQTT message processing
// --------------------------------------------------

void onMessage(
    char* topic,
    byte* payload,
    unsigned int length
) {
    Serial.printf("[MQTT] Topic: %s\n", topic);

    Serial.printf(
        "[MQTT] Payload size: %u bytes\n",
        length
    );

    Serial.print("[MQTT] HEX: ");

    for (unsigned int i = 0; i < length; i++) {
        Serial.printf("%02X ", payload[i]);
    }

    Serial.println();

    for (int i = 0; i < 4; i++) {

        size_t prefixLength = strlen(topics[i]) - 1;

        if (strncmp(topic, topics[i], prefixLength) != 0) {
            continue;
        }

        const char* measurement = topic + prefixLength;

        if (updateMeasurement(
                measurement,
                payload,
                length,
                readings[i])) {

            dirty = true;

            Serial.printf(
                "[MQTT] Updated %s: %s\n",
                roomNames[i],
                measurement
            );

        } else {

            Serial.printf(
                "[MQTT] Invalid measurement: %s\n",
                measurement
            );
        }

        return;
    }

    Serial.println("[MQTT] Unknown topic");
}

// --------------------------------------------------
// Wi-Fi initialization
// --------------------------------------------------

void initWiFi() {

    Serial.println("[WiFi] Initializing");

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);

    Serial.printf(
        "[WiFi] Connecting to SSID: %s\n",
        WIFI_SSID
    );

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    lastWifi = millis();
}

// --------------------------------------------------
// MQTT initialization
// --------------------------------------------------

void initMQTT() {

    Serial.printf(
        "[MQTT] Broker: %s:%d\n",
        MQTT_HOST,
        MQTT_PORT
    );

    mqtt.setServer(MQTT_HOST, MQTT_PORT);
    mqtt.setCallback(onMessage);
    mqtt.setBufferSize(1024);
    mqtt.setSocketTimeout(3);
    mqtt.setKeepAlive(30);
}

// --------------------------------------------------
// MQTT subscription
// --------------------------------------------------

bool subscribeTopic(const char* topic) {

    bool result = mqtt.subscribe(topic, 1);

    Serial.printf(
        "[MQTT] Subscribe %s: %s\n",
        topic,
        result ? "SENT" : "FAILED"
    );

    return result;
}

bool subscribeTopics() {

    if (ROOM == 4) {

        bool livingroom = subscribeTopic(topics[0]);
        bool outdoor = subscribeTopic(topics[3]);

        return livingroom && outdoor;
    }

    return subscribeTopic(topics[ROOM]);
}

// --------------------------------------------------
// MQTT connection
// --------------------------------------------------

void connectMQTT() {

    char clientId[40];

    snprintf(
        clientId,
        sizeof(clientId),
        "meteo-%d-%012llx",
        ROOM,
        (unsigned long long) ESP.getEfuseMac()
    );

    Serial.printf(
        "[MQTT] Connecting to %s:%d\n",
        MQTT_HOST,
        MQTT_PORT
    );

    Serial.printf(
        "[MQTT] Client ID: %s\n",
        clientId
    );

    bool connected;

    if (strlen(MQTT_USER) == 0) {

        Serial.println("[MQTT] Anonymous connection");

        connected = mqtt.connect(clientId);

    } else {

        Serial.println("[MQTT] Authenticated connection");

        connected = mqtt.connect(
            clientId,
            MQTT_USER,
            MQTT_PASSWORD
        );
    }

    if (!connected) {

        Serial.printf(
            "[MQTT] Connection failed. State: %d\n",
            mqtt.state()
        );

        return;
    }

    Serial.println("[MQTT] Successfully connected");

    if (!subscribeTopics()) {

        Serial.println("[MQTT] Subscription send failed");

        mqtt.disconnect();
    }
}

// --------------------------------------------------
// Connection maintenance
// --------------------------------------------------

void maintainConnections(uint32_t now) {

    if (WiFi.status() != WL_CONNECTED) {

        if (mqtt.connected()) {
            mqtt.disconnect();
        }

        if (now - lastWifi >= 15000) {

            lastWifi = now;

            Serial.printf(
                "[WiFi] Reconnecting. Status: %d\n",
                WiFi.status()
            );

            WiFi.reconnect();
        }

        return;
    }

    if (!mqtt.connected() &&
        now - lastMqtt >= 5000) {

        lastMqtt = now;

        connectMQTT();
    }

    if (mqtt.connected()) {
        mqtt.loop();
    }
}

// --------------------------------------------------
// Diagnostics
// --------------------------------------------------

void printDiagnostics() {

    Serial.println();
    Serial.println("==============================");

    Serial.printf("ROOM: %d\n", ROOM);
    Serial.printf("DEMO_MODE: %d\n", DEMO_MODE);

    Serial.printf(
        "WiFi status: %d\n",
        WiFi.status()
    );

    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

    Serial.printf(
        "WiFi RSSI: %d dBm\n",
        WiFi.RSSI()
    );

    Serial.printf(
        "MQTT broker: %s:%d\n",
        MQTT_HOST,
        MQTT_PORT
    );

    Serial.printf(
        "MQTT connected: %s\n",
        mqtt.connected() ? "YES" : "NO"
    );

    Serial.printf(
        "MQTT state: %d\n",
        mqtt.state()
    );

    if (ROOM == 4) {
        Serial.printf("Topic: %s\n", topics[0]);
        Serial.printf("Topic: %s\n", topics[3]);
    } else {
        Serial.printf("Topic: %s\n", topics[ROOM]);
    }

    Serial.println("==============================");
}

// --------------------------------------------------
// Setup
// --------------------------------------------------

void setup() {

    Serial.begin(115200);

    delay(1000);

    Serial.println();
    Serial.println("Meteo CrowPanel starting");

    Serial.printf(
        "Flash: %u bytes\n",
        ESP.getFlashChipSize()
    );

    Serial.printf(
        "PSRAM: %u bytes\n",
        ESP.getPsramSize()
    );

    if (!DEMO_MODE) {
        initWiFi();
        initMQTT();
    }

    Serial.println("[LCD] Initializing");

    if (!initDisplay()) {

        Serial.println("[LCD] Initialization failed");

        while (true) {
            delay(1000);
        }
    }

    Serial.println("[LCD] Successfully initialized");

    if (DEMO_MODE) {

        Serial.println("[DEMO] Loading measurements");

        demoMeasurements(readings);
    }

    printDiagnostics();

    Serial.println("[SYSTEM] Setup completed");
}

// --------------------------------------------------
// Main loop
// --------------------------------------------------

void loop() {

    uint32_t now = millis();

    if (!DEMO_MODE) {
        maintainConnections(now);
    }

    if (now - lastDebug >= 5000) {

        lastDebug = now;

        printDiagnostics();
    }

    bool online =
        !DEMO_MODE &&
        WiFi.status() == WL_CONNECTED &&
        mqtt.connected();

    if (dirty ||
        online != previousOnline ||
        (!DEMO_MODE && now - lastDraw >= 30000)) {

        renderDashboard(
            ROOM,
            readings,
            online,
            DEMO_MODE
        );

        dirty = false;
        previousOnline = online;
        lastDraw = now;
    }

    delay(10);
}
