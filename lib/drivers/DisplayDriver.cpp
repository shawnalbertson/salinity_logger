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
    : _epd(296, 128, dcPin, rstPin, csPin, sramCsPin, busyPin, &spi.bus())
{}

// ── begin ────────────────────────────────────────────────────
bool DisplayDriver::begin() {
    _epd.begin();
    // No gate-offset patch needed: 296×128 panel uses all 128 SSD1680 rows.
    _epd.setRotation(2);     // landscape, connector at right
    _epd.setTextWrap(false);
    LOG_INFO(TAG, "SSD1680 display ready (296x128)");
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

    // ── Data lines (left panel, x = 0..245) ──────────────────
    _epd.setCursor(0,   8); _epd.print(timeLine);
    _epd.setCursor(0,  32); _epd.print(latLine);
    _epd.setCursor(0,  56); _epd.print(lonLine);
    _epd.setCursor(0,  80); _epd.print(tempLine);
    _epd.setCursor(0, 104); _epd.print(salLine);

    // ── Vertical divider ─────────────────────────────────────
    _epd.drawFastVLine(246, 0, 128, EPD_BLACK);

    // ── Fish silhouette (right panel, x = 250..293) ─────────
    _drawFish(250, 4);

    _epd.display();
    LOG_DEBUG(TAG, "Display refreshed");
}

// ── _drawFish ────────────────────────────────────────────────
// Simple fish silhouette in a 44×120 px box at (sx, sy).
// Head faces up, tail faces down.
void DisplayDriver::_drawFish(int16_t sx, int16_t sy) {
    // Body – large corner radius gives an oval silhouette
    _epd.fillRoundRect(sx+ 7, sy+ 4, 30, 80, 12, EPD_BLACK);

    // Tail – two triangles; gap between them is the fork
    _epd.fillTriangle(sx+22, sy+82,  sx+ 6, sy+114,  sx+18, sy+100, EPD_BLACK);
    _epd.fillTriangle(sx+22, sy+82,  sx+38, sy+114,  sx+26, sy+100, EPD_BLACK);

    // Eye
    _epd.fillCircle(sx+22, sy+20, 3, EPD_WHITE);
    _epd.fillCircle(sx+22, sy+20, 2, EPD_BLACK);
}
