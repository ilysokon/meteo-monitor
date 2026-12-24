
#include <Arduino.h>
#include <Wire.h>
#include "display.h"

// ============================================================
// CrowPanel 7" DIS08070H V3.0
// ============================================================

static constexpr int LCD_WIDTH = 800;
static constexpr int LCD_HEIGHT = 480;

static constexpr int BACKLIGHT_PIN = 2;

static constexpr int I2C_SDA = 19;
static constexpr int I2C_SCL = 20;

static constexpr uint8_t PCA9557_ADDRESS = 0x18;

// ============================================================
// RGB display interface
// ============================================================

static Arduino_ESP32RGBPanel* rgbPanel =
    new Arduino_ESP32RGBPanel(
        41, 40, 39, 0,       // DE, VSYNC, HSYNC, PCLK

        14, 21, 47, 48, 45,  // R0 - R4
        9, 46, 3, 8, 16, 1,  // G0 - G5
        15, 7, 6, 5, 4,      // B0 - B4

        0,                  // HSYNC polarity
        40,                 // Horizontal front porch
        48,                 // Horizontal pulse width
        40,                 // Horizontal back porch

        0,                  // VSYNC polarity
        1,                  // Vertical front porch
        31,                 // Vertical pulse width
        13,                 // Vertical back porch

        1,                  // PCLK active negative
        15000000            // Pixel clock: 15 MHz
    );

// ============================================================
// Physical display and drawing canvas
// ============================================================

static Arduino_GFX* panel =
    new Arduino_RGB_Display(
        LCD_WIDTH,
        LCD_HEIGHT,
        rgbPanel,
        0,
        true
    );

Arduino_Canvas* gfx =
    new Arduino_Canvas(
        LCD_WIDTH,
        LCD_HEIGHT,
        panel
    );

// ============================================================
// I2C diagnostics
// ============================================================

static void scanI2C() {
    Serial.println("Scanning I2C bus...");

    int devices = 0;

    for (uint8_t address = 1; address < 127; address++) {
        Wire.beginTransmission(address);

        if (Wire.endTransmission() == 0) {
            Serial.printf(
                "I2C device found at 0x%02X\n",
                address
            );

            devices++;
        }
    }

    Serial.printf("I2C devices found: %d\n", devices);
}

// ============================================================
// PCA9557 register access
// ============================================================

static bool writeRegister(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(PCA9557_ADDRESS);

    Wire.write(reg);
    Wire.write(value);

    uint8_t result = Wire.endTransmission();

    if (result != 0) {
        Serial.printf(
            "PCA9557 error: register=0x%02X, error=%u\n",
            reg,
            result
        );

        return false;
    }

    Serial.printf(
        "PCA9557: register 0x%02X = 0x%02X\n",
        reg,
        value
    );

    return true;
}

// ============================================================
// PCA9557 initialization and LCD reset
// ============================================================

static bool initPCA9557() {
    Serial.println("Initializing PCA9557...");

    Wire.begin(I2C_SDA, I2C_SCL);
    Wire.setClock(100000);

    scanI2C();

    Wire.beginTransmission(PCA9557_ADDRESS);

    if (Wire.endTransmission() != 0) {
        Serial.println("PCA9557 not found!");
        return false;
    }

    // Proposed LCD reset sequence
    if (!writeRegister(0x01, 0x00)) return false;
    if (!writeRegister(0x03, 0x00)) return false;

    delay(20);

    if (!writeRegister(0x01, 0x01)) return false;

    delay(100);

    if (!writeRegister(0x03, 0x02)) return false;

    Serial.println("PCA9557 initialized");

    return true;
}

// ============================================================
// Full-screen colour test
// ============================================================

static void testColor(
    uint16_t color,
    const char* name
) {
    Serial.printf("Testing color: %s\n", name);

    gfx->fillScreen(color);
    gfx->flush();

    delay(3000);
}

// ============================================================
// Text and geometry test
// ============================================================

static void testGraphics() {
    Serial.println("Testing graphics...");

    gfx->fillScreen(0x0000);

    // White display border
    gfx->drawRect(
        0, 0,
        LCD_WIDTH, LCD_HEIGHT,
        0xFFFF
    );

    // Title
    gfx->setTextColor(0xFFFF);
    gfx->setTextSize(5);
    gfx->setCursor(40, 40);
    gfx->println("METEO");

    // Display information
    gfx->setTextSize(3);
    gfx->setCursor(40, 110);
    gfx->println("CrowPanel 7 V3.0");

    gfx->setCursor(40, 150);
    gfx->println("800 x 480");

    // RGB rectangles
    gfx->fillRect(40, 220, 220, 100, 0xF800);
    gfx->fillRect(290, 220, 220, 100, 0x07E0);
    gfx->fillRect(540, 220, 220, 100, 0x001F);

    // PSRAM information
    gfx->setTextSize(2);
    gfx->setCursor(40, 380);

    gfx->printf(
        "PSRAM: %u bytes",
        ESP.getPsramSize()
    );

    gfx->setCursor(40, 410);
    gfx->println("Display test completed");

    gfx->flush();

    delay(10000);
}

// ============================================================
// Display initialization
// ============================================================

bool initDisplay() {
    Serial.begin(115200);

    delay(1000);

    Serial.println();
    Serial.println("================================");
    Serial.println("CrowPanel 7 V3.0 DISPLAY TEST");
    Serial.println("================================");

    Serial.printf(
        "Flash size: %u bytes\n",
        ESP.getFlashChipSize()
    );

    Serial.printf(
        "PSRAM size: %u bytes\n",
        ESP.getPsramSize()
    );

    Serial.printf(
        "Free PSRAM: %u bytes\n",
        ESP.getFreePsram()
    );

    // Disable backlight during initialization
    pinMode(BACKLIGHT_PIN, OUTPUT);
    digitalWrite(BACKLIGHT_PIN, LOW);

    // Initialize I/O expander
    if (!initPCA9557()) {
        Serial.println("PCA9557 initialization failed");
        return false;
    }

    // Initialize RGB display
    Serial.println("Initializing RGB display...");

    if (!gfx->begin()) {
        Serial.println("RGB initialization failed!");
        return false;
    }

    gfx->setRotation(0);

    Serial.println("RGB display initialized");

    Serial.printf(
        "Display dimensions: %d x %d\n",
        gfx->width(),
        gfx->height()
    );

    Serial.printf(
        "Free PSRAM after initialization: %u bytes\n",
        ESP.getFreePsram()
    );

    // Enable backlight
    digitalWrite(BACKLIGHT_PIN, HIGH);

    Serial.println("Backlight enabled");

    delay(500);

    // Run colour tests
    testColor(0xF800, "RED");
    testColor(0x07E0, "GREEN");
    testColor(0x001F, "BLUE");
    testColor(0xFFFF, "WHITE");
    testColor(0x0000, "BLACK");

    // Run graphics test
    testGraphics();

    Serial.println("================================");
    Serial.println("DISPLAY TEST COMPLETED");
    Serial.println("================================");

    return true;
}
