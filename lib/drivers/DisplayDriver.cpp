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
    _epd.applyGateOffset();
    _epd.setRotation(2);
    _epd.setTextWrap(false);
    LOG_INFO(TAG, "SSD1680 display ready (250x122)");
    return true;
}

// ── render ───────────────────────────────────────────────────
void DisplayDriver::render(const char* timeLine,
                           const char* latLine,
                           const char* lonLine,
                           const char* tempLine,
                           const char* salLine) {
    _epd.clearBuffer();
    _epd.setTextColor(EPD_BLACK);
    _epd.setTextSize(2);

    _epd.setCursor(0,   8); _epd.print(timeLine);
    _epd.setCursor(0,  32); _epd.print(latLine);
    _epd.setCursor(0,  56); _epd.print(lonLine);
    _epd.setCursor(0,  80); _epd.print(tempLine);
    _epd.setCursor(0, 104); _epd.print(salLine);

    _epd.display();
    LOG_DEBUG(TAG, "Display refreshed");
}
