#pragma once

#include <Arduino.h>

struct NetatmoEvent {
    String deviceId;
    String moduleId;

    double value = 0.0;
    int64_t timestamp = 0;
};

class AvroDeserializer {

public:

    static bool deserialize(
        const uint8_t* payload,
        size_t length,
        NetatmoEvent& event
    );
};