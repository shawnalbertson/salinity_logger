#pragma once
// ============================================================
//  DisplayDriver.h  –  Adafruit SSD1680 e-ink display driver
//
//  Wraps Adafruit_SSD1680 (250×122 tri-color FeatherWing).
//  Callers supply pre-formatted strings; this class owns all
//  rendering details (layout, text size, colors).
//
//  The SSD1680 controller has 128 rows of internal RAM but the
//  panel is only 122 rows tall.  The 6 surplus rows contain
//  uninitialised data that appears as a noise bar at the top
//  edge (rotation 0).  PatchedSSD1680::applyGateOffset() sends
//  Driver Output Control (0x01) with a gate-start of 6 to skip
//  those rows, exposing EPD_command() which is protected on the
//  base class.
//
//  Layout (text size 2, 12×16 px/char, 250×122 display):
//    y=  8  datetime   e.g. "22 May 2026 14:39:05"
//    y= 32  latitude   e.g. "44 12.123 N"
//    y= 56  longitude  e.g. "122 12.123 W"
//    y= 80  temperature  e.g. "T: 4.512 C"
//    y=104  salinity     e.g. "SAL: 35.123 PSU"
// ============================================================
#include "ArduinoSpi.h"
#include <Adafruit_EPD.h>
#include <stdint.h>

// ── SSD1680 gate-offset patch ────────────────────────────────
class PatchedSSD1680 : public Adafruit_SSD1680 {
public:
    using Adafruit_SSD1680::Adafruit_SSD1680;

    void applyGateOffset() {
        uint8_t buf[3] = {
            0x79,   // MUX: (122 - 1) = 121 = 0x79
            0x00,   // gate scanning order: normal
            0x06    // gate start position: skip 6 garbage rows
        };
        EPD_command(0x01, buf, 3);
    }
};

// ── DisplayDriver ────────────────────────────────────────────
class DisplayDriver {
public:
    DisplayDriver(ArduinoSpi& spi,
                  int8_t csPin, int8_t dcPin,
                  int8_t rstPin, int8_t sramCsPin, int8_t busyPin);

    /// Initialise the EPD hardware.  Returns false if begin() fails.
    bool begin();

    /// Clear the display and draw five text lines, then trigger a
    /// full e-ink refresh (blocks ~2-4 s while panel updates).
    /// Pass an empty string "" to leave a line blank.
    void render(const char* timeLine,
                const char* latLine,
                const char* lonLine,
                const char* tempLine,
                const char* salLine);

private:
    PatchedSSD1680 _epd;
};
