
#include "dashboard.h"
#include "display.h"
#include "config.h"

#include <math.h>

// Display dimensions
static constexpr int SCREEN_WIDTH  = 800;
static constexpr int SCREEN_HEIGHT = 480;

// Convert RGB888 to RGB565
static constexpr uint16_t rgb(uint32_t c) {
    return ((c >> 8) & 0xF800)
         | ((c >> 5) & 0x07E0)
         | ((c >> 3) & 0x001F);
}

// Meteo colour palette
static constexpr uint16_t COLOR_BG      = rgb(0x0B121C);
static constexpr uint16_t COLOR_CARD    = rgb(0x182433);
static constexpr uint16_t COLOR_WHITE   = rgb(0xF1F5F9);
static constexpr uint16_t COLOR_GRAY    = rgb(0x94A3B8);
static constexpr uint16_t COLOR_RED     = rgb(0xF87171);
static constexpr uint16_t COLOR_GREEN   = rgb(0x4ADE80);
static constexpr uint16_t COLOR_YELLOW  = rgb(0xFBBF24);
static constexpr uint16_t COLOR_ORANGE  = rgb(0xFB923C);
static constexpr uint16_t COLOR_BLUE    = rgb(0x38BDF8);
static constexpr uint16_t COLOR_PURPLE  = rgb(0xC4B5FD);
static constexpr uint16_t COLOR_TEAL    = rgb(0x2DD4BF);

static constexpr uint16_t COLOR_OUTDOOR = rgb(0x102638);
static constexpr uint16_t COLOR_BORDER  = rgb(0x28506A);


// Draw text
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


// Draw right-aligned text
static void rightText(
    int right,
    int y,
    const String& s,
    int size,
    uint16_t color
) {
    int width = s.length() * 6 * size;

    text(
        right - width,
        y,
        s,
        size,
        color
    );
}


// Format measurement value
static String val(float v, int decimals = 0) {
    return isfinite(v)
        ? String(v, decimals)
        : String("--");
}


// Air quality colour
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


// CO2 colour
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


// Check measurement freshness
static bool stale(const Measurements& m) {
    return !m.received ||
           millis() - m.receivedAt > STALE_MS;
}


// Draw measurement value and unit
static void measurementValue(
    int x,
    int y,
    int availableWidth,
    const String& value,
    const char* unit,
    uint16_t color,
    int size
) {
    String unitText(unit);

    int unitSize = 2;

    int unitWidth = unitText.length() * 6 * unitSize;

    int spacing = unitText.length() > 0 ? 8 : 0;

    // Reduce font size if the value is too wide
    while (
        size > 1 &&
        value.length() * 6 * size +
            unitWidth + spacing > availableWidth
    ) {
        size--;
    }

    text(
        x,
        y,
        value,
        size,
        color
    );

    if (unitText.length() > 0) {
        text(
            x + value.length() * 6 * size + spacing,
            y + size * 8 - unitSize * 8,
            unitText,
            unitSize,
            color
        );
    }
}


// Draw measurement card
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
        x, y, w, h,
        7,
        COLOR_CARD
    );

    text(
        x + 12,
        y + 10,
        label,
        2,
        COLOR_GRAY
    );

    measurementValue(
        x + 12,
        y + 42,
        w - 24,
        value,
        unit,
        color,
        size
    );
}


// Main dashboard header
static void header(
    const String& name,
    bool online,
    bool demo,
    bool old
) {
    text(
        12,
        12,
        name,
        3,
        COLOR_WHITE
    );

    const char* status =
        demo    ? "DEMO" :
        !online ? "OFFLINE" :
        old     ? "STALE" :
                  "ONLINE";

    uint16_t color =
        demo           ? COLOR_YELLOW :
        online && !old ? COLOR_GREEN :
                         COLOR_RED;

    gfx->fillCircle(
        676,
        22,
        5,
        color
    );

    rightText(
        790,
        14,
        status,
        2,
        color
    );
}


// Air quality bar
static void airQuality(
    const Measurements& a
) {
    gfx->fillRoundRect(
        10,
        48,
        780,
        32,
        5,
        COLOR_CARD
    );

    text(
        22,
        56,
        "Air quality",
        2,
        COLOR_WHITE
    );

    rightText(
        775,
        56,
        a.quality,
        2,
        qualityColor(a.quality)
    );
}


// Outdoor section
static void renderOutdoorSection(
    const Measurements& outdoor,
    bool connected,
    bool demo
) {
    constexpr int X = 10;
    constexpr int Y = 334;
    constexpr int W = 780;
    constexpr int H = 136;

    // Separate outdoor background
    gfx->fillRoundRect(
        X, Y, W, H,
        7,
        COLOR_OUTDOOR
    );

    gfx->drawRoundRect(
        X, Y, W, H,
        7,
        COLOR_BORDER
    );

    // Outdoor title
    text(
        X + 12,
        Y + 10,
        "Meteo - Outdoor",
        3,
        COLOR_WHITE
    );

    // Outdoor data status
    const char* status =
        demo              ? "DEMO" :
        !connected        ? "OFFLINE" :
        !outdoor.received ? "NO DATA" :
        stale(outdoor)    ? "STALE" :
                            "LIVE";

    uint16_t statusColor =
        demo                          ? COLOR_YELLOW :
        connected && !stale(outdoor)  ? COLOR_GREEN :
                                        COLOR_RED;

    rightText(
        X + W - 15,
        Y + 14,
        status,
        2,
        statusColor
    );

    // Vertical divider
    gfx->drawFastVLine(
        400,
        Y + 45,
        80,
        COLOR_BORDER
    );

    // Outdoor temperature
    text(
        X + 15,
        Y + 48,
        "Temperature",
        2,
        COLOR_GRAY
    );

    measurementValue(
        X + 15,
        Y + 76,
        360,
        val(outdoor.temperature, 1),
        "C",
        COLOR_BLUE,
        6
    );

    // Outdoor humidity
    text(
        420,
        Y + 48,
        "Humidity",
        2,
        COLOR_GRAY
    );

    measurementValue(
        420,
        Y + 76,
        350,
        val(outdoor.humidity),
        "%",
        COLOR_TEAL,
        6
    );
}


// Living room + Outdoor dashboard
static void renderLivingroom(
    const Measurements& indoor,
    const Measurements& outdoor,
    bool connected,
    bool demo
) {
    header(
        "Meteo - Living room",
        connected,
        demo,
        stale(indoor)
    );

    airQuality(indoor);

    // Indoor temperature
    metric(
        10, 90, 385, 100,
        "Temperature",
        val(indoor.temperature, 1),
        "C",
        COLOR_ORANGE,
        6
    );

    // Indoor humidity
    metric(
        405, 90, 385, 100,
        "Humidity",
        val(indoor.humidity),
        "%",
        COLOR_BLUE,
        6
    );

    // Indoor CO2
    metric(
        10, 200, 253, 100,
        "CO2",
        val(indoor.co2),
        "ppm",
        coColor(indoor.co2),
        5
    );

    // Indoor pressure
    metric(
        273, 200, 254, 100,
        "Pressure",
        val(indoor.pressure * 0.750061683f, 1),
        "mmHg",
        COLOR_PURPLE,
        4
    );

    // Indoor noise
    metric(
        537, 200, 253, 100,
        "Noise",
        val(indoor.noise),
        "dB",
        COLOR_TEAL,
        5
    );

    // Ventilation warning
    if (
        isfinite(indoor.co2) &&
        indoor.co2 >= 1500
    ) {
        text(
            12,
            310,
            "Ventilation recommended",
            2,
            COLOR_RED
        );
    }

    // Separate outdoor area
    renderOutdoorSection(
        outdoor,
        connected,
        demo
    );
}


// Bedroom, Babyroom and Outdoor dashboards
static void renderIndividualRoom(
    int room,
    const Measurements& a,
    bool connected,
    bool demo
) {
    header(
        String("Meteo - ") + roomNames[room],
        connected,
        demo,
        stale(a)
    );

    airQuality(a);

    metric(
        10, 90, 385, 160,
        "Temperature",
        val(a.temperature, 1),
        "C",
        room == 3 ? COLOR_BLUE : COLOR_ORANGE,
        8
    );

    metric(
        405, 90, 385, 160,
        "Humidity",
        val(a.humidity),
        "%",
        COLOR_TEAL,
        8
    );

    if (room == 3) {

        metric(
            10, 260, 780, 170,
            "PM2.5",
            val(a.pm25),
            "",
            COLOR_YELLOW,
            10
        );

    } else {

        metric(
            10, 260, 780, 170,
            "CO2",
            val(a.co2),
            "ppm",
            coColor(a.co2),
            10
        );

        if (
            isfinite(a.co2) &&
            a.co2 >= 1500
        ) {
            text(
                12,
                445,
                "Ventilation recommended",
                2,
                COLOR_RED
            );
        }
    }
}


// Main rendering function
void renderDashboard(
    int room,
    const Measurements (&m)[4],
    bool connected,
    bool demo
) {
    gfx->fillScreen(COLOR_BG);
    gfx->setTextWrap(false);

    if (room == 0 || room == 4) {

        // Living room + Outdoor
        renderLivingroom(
            m[0],
            m[3],
            connected,
            demo
        );

    } else if (room >= 1 && room <= 3) {

        // Individual room
        renderIndividualRoom(
            room,
            m[room],
            connected,
            demo
        );
    }

    gfx->flush();
}
