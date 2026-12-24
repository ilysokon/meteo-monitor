
#include "dashboard.h"
#include "display.h"
#include "config.h"

#include <math.h>

// Convert RGB888 to RGB565
static constexpr uint16_t rgb(uint32_t c) {
    return ((c >> 8) & 0xF800)
         | ((c >> 5) & 0x07E0)
         | ((c >> 3) & 0x001F);
}

// Meteo colour palette
static constexpr uint16_t COLOR_BG     = rgb(0x0B121C);
static constexpr uint16_t COLOR_CARD   = rgb(0x182433);
static constexpr uint16_t COLOR_WHITE  = rgb(0xF1F5F9);
static constexpr uint16_t COLOR_GRAY   = rgb(0x94A3B8);
static constexpr uint16_t COLOR_RED    = rgb(0xF87171);
static constexpr uint16_t COLOR_GREEN  = rgb(0x4ADE80);
static constexpr uint16_t COLOR_YELLOW = rgb(0xFBBF24);
static constexpr uint16_t COLOR_ORANGE = rgb(0xFB923C);
static constexpr uint16_t COLOR_BLUE   = rgb(0x38BDF8);
static constexpr uint16_t COLOR_PURPLE = rgb(0xC4B5FD);
static constexpr uint16_t COLOR_TEAL   = rgb(0x2DD4BF);


static void text(
    int x,
    int y,
    const String& s,
    int size,
    uint16_t color
) {
    gfx->setTextSize(size);
    gfx->setTextColor(color);
    gfx->setCursor(x, y);
    gfx->print(s);
}


static String val(float v, int decimals = 0) {
    return isfinite(v)
        ? String(v, decimals)
        : String("--");
}


static uint16_t qualityColor(const String& q) {
    if (q == "POOR") {
        return COLOR_RED;
    }

    if (q == "GOOD") {
        return COLOR_GREEN;
    }

    if (q == "MODERATE") {
        return COLOR_YELLOW;
    }

    return COLOR_GRAY;
}


static uint16_t coColor(float v) {
    if (!isfinite(v)) {
        return COLOR_GRAY;
    }

    if (v < 800) {
        return COLOR_GREEN;
    }

    if (v < 1000) {
        return COLOR_YELLOW;
    }

    if (v < 1500) {
        return COLOR_ORANGE;
    }

    return COLOR_RED;
}


static void metric(
    int x,
    int y,
    int w,
    int h,
    const char* label,
    const String& value,
    const char* unit,
    uint16_t color,
    int size
) {
    gfx->fillRoundRect(
        x, y, w, h, 7, COLOR_CARD
    );

    text(
        x + 10,
        y + 8,
        label,
        2,
        COLOR_GRAY
    );

    int yy = y + (h < 60 ? 25 : 30);

    text(x + 10, yy, value, size, color);

    if (*unit) {
        text(
            x + 10 + value.length() * 6 * size + 5,
            yy + size * 8 - 16,
            unit,
            2,
            color
        );
    }
}


static bool stale(const Measurements& m) {
    return !m.received ||
           millis() - m.receivedAt > STALE_MS;
}


static void header(
    const char* name,
    bool online,
    bool demo,
    bool old
) {
    text(10, 8, name, 3, COLOR_WHITE);

    const char* status =
        demo    ? "DEMO" :
        !online ? "OFFLINE" :
        old     ? "STALE" :
                  "ONLINE";

    uint16_t color =
        demo           ? COLOR_YELLOW :
        online && !old ? COLOR_GREEN :
                         COLOR_RED;

    text(360, 12, status, 2, color);
}


void renderDashboard(
    int room,
    const Measurements (&m)[4],
    bool connected,
    bool demo
) {
    gfx->fillScreen(COLOR_BG);
    gfx->setTextWrap(false);

    // Combined Living room + Outdoor dashboard
    if (room == 4) {

        header(
            "METEO HOME",
            connected,
            demo,
            stale(m[0]) || stale(m[3])
        );

        for (int i = 0; i < 2; i++) {

            int r = i ? 3 : 0;
            int x = i ? 244 : 8;

            const auto& a = m[r];

            gfx->fillRoundRect(
                x, 38, 228, 164, 7, COLOR_CARD
            );

            text(
                x + 10, 48,
                roomNames[r],
                2, COLOR_WHITE
            );

            text(
                x + 10, 78,
                val(a.temperature, 1),
                5,
                i ? COLOR_BLUE : COLOR_ORANGE
            );

            text(
                x + 165, 100,
                "C", 2, COLOR_GRAY
            );

            text(
                x + 10, 135,
                String("Humidity ") +
                    val(a.humidity) + "%",
                2, COLOR_BLUE
            );

            text(
                x + 10, 174,
                a.quality,
                2, qualityColor(a.quality)
            );
        }

        metric(
            8, 210, 110, 78,
            "CO2 ppm",
            val(m[0].co2),
            "",
            coColor(m[0].co2),
            3
        );

        metric(
            126, 210, 110, 78,
            "PM2.5",
            val(m[3].pm25),
            "",
            COLOR_YELLOW,
            3
        );

        metric(
            244, 210, 110, 78,
            "mmHg",
            val(m[0].pressure, 1),
            "",
            COLOR_PURPLE,
            2
        );

        metric(
            362, 210, 110, 78,
            "Noise dB",
            val(m[0].noise),
            "",
            COLOR_TEAL,
            3
        );

    } else {

        // Individual room dashboard
        const auto& a = m[room];

        header(
            roomNames[room],
            connected,
            demo,
            stale(a)
        );

        gfx->fillRoundRect(
            10, 39, 460, 32, 5, COLOR_CARD
        );

        text(
            20, 47,
            "Air quality",
            2, COLOR_WHITE
        );

        text(
            460 - a.quality.length() * 12,
            47,
            a.quality,
            2,
            qualityColor(a.quality)
        );

        metric(
            10, 81, 225, 102,
            "Temperature",
            val(a.temperature, 1),
            "C",
            COLOR_ORANGE,
            5
        );

        metric(
            245, 81, 225, 102,
            "Humidity",
            val(a.humidity),
            "%",
            COLOR_BLUE,
            5
        );

        // Living room
        if (room == 0) {

            metric(
                10, 193, 225, 110,
                "CO2 ppm",
                val(a.co2),
                "",
                coColor(a.co2),
                5
            );

            metric(
                245, 193, 225, 53,
                "Pressure mmHg",
                val(a.pressure, 1),
                "",
                COLOR_PURPLE,
                2
            );

            metric(
                245, 253, 225, 50,
                "Noise dB",
                val(a.noise),
                "",
                COLOR_TEAL,
                2
            );

        // Outdoor
        } else if (room == 3) {

            metric(
                10, 193, 460, 110,
                "PM2.5",
                val(a.pm25),
                "",
                COLOR_YELLOW,
                7
            );

        // Bedroom and Babyroom
        } else {

            metric(
                10, 193, 460, 110,
                "CO2 ppm",
                val(a.co2),
                "",
                coColor(a.co2),
                7
            );
        }
    }

    // Ventilation warning
    int co2Room = room == 4 ? 0 : room;

    if (
        room != 3 &&
        isfinite(m[co2Room].co2) &&
        m[co2Room].co2 >= 1500
    ) {
        text(
            10, 306,
            "Ventilation recommended",
            1,
            COLOR_RED
        );
    }

    gfx->flush();
}
