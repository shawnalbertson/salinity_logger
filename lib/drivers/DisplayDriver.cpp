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

    // ── Salmon silhouette (right panel, x = 250..293) ────────
    _drawSalmon(250, 4);

    _epd.display();
    LOG_DEBUG(TAG, "Display refreshed");
}

// ── _drawSalmon ───────────────────────────────────────────────
// All coordinates are relative to (sx, sy) – the top-left corner
// of the 44×120 px bounding box.  Head faces up, tail faces down.
//
// Anatomy map (local y):
//   0.. 11  snout (tapered tip)
//   9.. 26  head
//  24.. 86  main body (oval, 30 px wide at centre)
//  84.. 99  caudal peduncle (narrowing neck)
//  97..120  forked tail (two lobes with V-notch)
//  Side features:
//    dorsal fin  right, y=23..52
//    pectoral fin left,  y=34..56
//    adipose fin right,  y=68..78  (small fleshy nub – sockeye trait)
// ─────────────────────────────────────────────────────────────
void DisplayDriver::_drawSalmon(int16_t sx, int16_t sy) {

    // ── Snout ─────────────────────────────────────────────────
    _epd.fillTriangle(sx+22, sy+  0,
                      sx+14, sy+ 11,
                      sx+30, sy+ 11,  EPD_BLACK);

    // ── Head ─────────────────────────────────────────────────
    _epd.fillRoundRect(sx+11, sy+  9, 22, 18, 5, EPD_BLACK);

    // ── Body ─────────────────────────────────────────────────
    _epd.fillRoundRect(sx+ 7, sy+ 24, 30, 62, 9, EPD_BLACK);

    // ── Caudal peduncle ──────────────────────────────────────
    _epd.fillRoundRect(sx+15, sy+ 84, 14, 16, 3, EPD_BLACK);

    // ── Tail: two lobes; the V-notch is the unpainted gap ────
    _epd.fillTriangle(sx+22, sy+ 97,   // root (top of fork)
                      sx+ 5, sy+120,   // left tip
                      sx+17, sy+109,   // inner left edge
                      EPD_BLACK);
    _epd.fillTriangle(sx+22, sy+ 97,   // root
                      sx+39, sy+120,   // right tip
                      sx+27, sy+109,   // inner right edge
                      EPD_BLACK);

    // ── Dorsal fin (right side, upper body) ──────────────────
    _epd.fillTriangle(sx+36, sy+ 30,   // forward attach point
                      sx+43, sy+ 23,   // tip
                      sx+37, sy+ 52,   // rear attach point
                      EPD_BLACK);

    // ── Pectoral fin (left side, just behind head) ───────────
    _epd.fillTriangle(sx+ 8, sy+ 34,   // forward attach point
                      sx+ 1, sy+ 44,   // tip
                      sx+ 8, sy+ 56,   // rear attach point
                      EPD_BLACK);

    // ── Adipose fin (right side, lower body) ─────────────────
    // Small fleshy nub characteristic of salmonids
    _epd.fillTriangle(sx+36, sy+ 68,
                      sx+42, sy+ 73,
                      sx+36, sy+ 78,   EPD_BLACK);

    // ── Eye ──────────────────────────────────────────────────
    _epd.fillCircle( sx+21, sy+ 15, 3, EPD_WHITE);  // socket (clears head fill)
    _epd.drawCircle( sx+21, sy+ 15, 3, EPD_BLACK);  // iris ring
    _epd.fillCircle( sx+21, sy+ 15, 1, EPD_BLACK);  // pupil
}
