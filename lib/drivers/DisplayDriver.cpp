// ============================================================
//  DisplayDriver.cpp
// ============================================================
#include "DisplayDriver.h"
#include <Adafruit_EPD.h>
#include "Logger.h"
#include <Arduino.h>

static const char* TAG = "DISP_DRV";

// ── Constructor ──────────────────────────────────────────────
DisplayDriver::DisplayDriver(ArduinoSpi& spi,
                             int8_t csPin, int8_t dcPin,
                             int8_t rstPin, int8_t sramCsPin, int8_t busyPin)
    : _epd(250, 122, dcPin, rstPin, csPin, sramCsPin, busyPin, &spi.bus())
{}

// ── begin ────────────────────────────────────────────────────
bool DisplayDriver::begin() {
    _epd.begin();
    // _epd.fillScreen(EPD_WHITE);  // force all SRAM to a known state
    // _epd.display();              // push it to the panel once at startup
    _epd.applyGateOffset();
    _epd.setRotation(2);          // landscape, connector at right
    _epd.setTextWrap(false);
    LOG_INFO(TAG, "SSD1680 display ready (250x122)");
    return true;
}

// ── render ───────────────────────────────────────────────────
void DisplayDriver::render(const char* timeLine,
                           const char* latLine,
                           const char* lonLine) {
    _epd.clearBuffer();
    _epd.setTextColor(EPD_BLACK);
    _epd.setTextSize(2);

    _epd.setCursor(0, 8);
    _epd.print(timeLine);

    _epd.setCursor(0, 32);
    _epd.print(latLine);

    _epd.setCursor(0, 56);
    _epd.print(lonLine);

    _epd.display();
    LOG_DEBUG(TAG, "Display refreshed");
}
