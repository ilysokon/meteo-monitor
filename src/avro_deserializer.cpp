
#include "avro_deserializer.h"

#include <cstring>
#include <cmath>

namespace {

class AvroReader {

private:

    const uint8_t* data;
    size_t length;
    size_t position = 0;

public:

    AvroReader(
        const uint8_t* data,
        size_t length
    ) : data(data), length(length) {}

    size_t remaining() const {
        return length - position;
    }

    // Avro variable-length unsigned integer
    bool readVarint(uint64_t& value) {

        value = 0;

        for (unsigned int i = 0; i < 10; i++) {

            if (remaining() == 0) {
                return false;
            }

            uint8_t byte = data[position++];

            // Prevent 64-bit overflow.
            if (i == 9 && (byte & 0xFE) != 0) {
                return false;
            }

            value |=
                static_cast<uint64_t>(byte & 0x7F)
                << (7 * i);

            if ((byte & 0x80) == 0) {
                return true;
            }
        }

        return false;
    }

    // Avro long: ZigZag + variable-length encoding
    bool readLong(int64_t& value) {

        uint64_t raw;

        if (!readVarint(raw)) {
            return false;
        }

        value = static_cast<int64_t>(raw >> 1);

        if (raw & 1) {
            value = -value - 1;
        }

        return true;
    }

    // Avro string: length + UTF-8 bytes
    bool readString(String& value) {

        int64_t stringLength;

        if (!readLong(stringLength)) {
            return false;
        }

        if (stringLength < 0 ||
            static_cast<uint64_t>(stringLength) >
                remaining()) {

            return false;
        }

        // Application-specific safety limit.
        if (stringLength > 256) {
            return false;
        }

        value = "";

        if (stringLength > 0 &&
            !value.reserve(
                static_cast<unsigned int>(stringLength)
            )) {

            return false;
        }

        for (int64_t i = 0; i < stringLength; i++) {

            if (!value.concat(
                    static_cast<char>(data[position++]))) {

                return false;
            }
        }

        return true;
    }

    // Avro double: IEEE 754, little-endian
    bool readDouble(double& value) {

        static_assert(
            sizeof(double) == 8,
            "Avro requires 64-bit double"
        );

        if (remaining() < 8) {
            return false;
        }

        uint64_t bits = 0;

        for (unsigned int i = 0; i < 8; i++) {

            bits |=
                static_cast<uint64_t>(data[position++])
                << (8 * i);
        }

        memcpy(&value, &bits, sizeof(value));

        return std::isfinite(value);
    }
};

} // namespace


bool AvroDeserializer::deserialize(
    const uint8_t* payload,
    size_t length,
    NetatmoEvent& event
) {

    if (payload == nullptr || length == 0) {
        return false;
    }

    AvroReader reader(payload, length);

    NetatmoEvent decoded;

    if (!reader.readString(decoded.deviceId)) {
        return false;
    }

    if (!reader.readString(decoded.moduleId)) {
        return false;
    }

    if (!reader.readDouble(decoded.value)) {
        return false;
    }

    if (!reader.readLong(decoded.timestamp)) {
        return false;
    }

    // Reject unexpected trailing bytes.
    if (reader.remaining() != 0) {
        return false;
    }

    event = decoded;

    return true;
}
