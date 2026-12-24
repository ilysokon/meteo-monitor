
#include "measurements.h"
#include "avro_deserializer.h"

#include <cmath>
#include <cstring>
#include <cfloat>

const char* const roomNames[4] = {
    "Living room",
    "Bedroom",
    "Babyroom",
    "Outdoor"
};

const char* const topics[4] = {
    "meteo/livingroom/measurements/+",
    "meteo/bedroom/measurements/+",
    "meteo/babyroom/measurements/+",
    "meteo/outdoor/measurements/+"
};

// --------------------------------------------------
// Demo measurements
// --------------------------------------------------

void demoMeasurements(Measurements (&m)[4]) {

    const float t[] = {
        19.3, 22.3, 19.3, 0.5
    };

    const float h[] = {
        57, 57, 64, 70
    };

    const float c[] = {
        2665, 2665, 1634, NAN
    };

    for (int i = 0; i < 4; i++) {

        m[i].temperature = t[i];
        m[i].humidity = h[i];
        m[i].co2 = c[i];

        m[i].quality =
            i == 3 ? "UNKNOWN" : "POOR";

        m[i].received = true;
        m[i].receivedAt = millis();
    }

    m[0].pressure = 775.9;
    m[0].noise = 60;
}

// --------------------------------------------------
// CO2-based air quality
// --------------------------------------------------

static String calculateAirQuality(float co2) {

    if (isnan(co2)) {
        return "UNKNOWN";
    }

    if (co2 < 800) {
        return "GOOD";
    }

    if (co2 < 1000) {
        return "MODERATE";
    }

    return "POOR";
}

// --------------------------------------------------
// Update measurement from Avro event
// --------------------------------------------------

bool updateMeasurement(
    const char* measurement,
    const uint8_t* payload,
    size_t length,
    Measurements& m
) {

    NetatmoEvent event;

    if (!AvroDeserializer::deserialize(
            payload,
            length,
            event)) {

        Serial.printf(
            "[AVRO] Deserialization failed. Bytes: %u\n",
            static_cast<unsigned int>(length)
        );

        return false;
    }

    Serial.println("[AVRO] NetatmoEvent decoded");

    Serial.printf(
        "[AVRO] Device ID: %s\n",
        event.deviceId.c_str()
    );

    Serial.printf(
        "[AVRO] Module ID: %s\n",
        event.moduleId.c_str()
    );

    Serial.printf(
        "[AVRO] Value: %.3f\n",
        event.value
    );

    Serial.printf(
        "[AVRO] Timestamp: %lld\n",
        static_cast<long long>(event.timestamp)
    );

    if (event.value > FLT_MAX ||
        event.value < -FLT_MAX) {

        return false;
    }

    float value = static_cast<float>(event.value);

    if (strcmp(measurement, "temperature") == 0) {

        m.temperature = value;

    } else if (strcmp(measurement, "humidity") == 0) {

        m.humidity = value;

    } else if (strcmp(measurement, "co2") == 0) {

        m.co2 = value;
        m.quality = calculateAirQuality(value);

    } else if (strcmp(measurement, "pressure") == 0) {

        m.pressure = value;

    } else if (strcmp(measurement, "noise") == 0) {

        m.noise = value;

    } else if (strcmp(measurement, "pm25") == 0) {

        m.pm25 = value;

    } else {

        Serial.printf(
            "[AVRO] Unknown measurement: %s\n",
            measurement
        );

        return false;
    }

    m.received = true;
    m.receivedAt = millis();

    return true;
}
