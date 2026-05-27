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
//    y=  0  datetime line  e.g. "22 May 2026 14:39:05"
//    y= 24  latitude line  e.g. "44 12.123 N"
//    y= 48  longitude line e.g. "122 12.123 W"
// ============================================================
#include "ArduinoSpi.h"
#include <Adafruit_EPD.h>
#include <stdint.h>

// ── SSD1680 gate-offset patch ────────────────────────────────
class PatchedSSD1680 : public Adafruit_SSD1680 {
public:
    using Adafruit_SSD1680::Adafruit_SSD1680;   // inherit constructors

    /// Write Driver Output Control (reg 0x01) to skip the 6
    /// uninitialised gate rows at the top of the controller RAM.
    /// Call once, immediately after begin().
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

    /// Clear the display and draw three text lines, then trigger a
    /// full e-ink refresh (blocks ~2–4 s while panel updates).
    void render(const char* timeLine,
                const char* latLine,
                const char* lonLine);

private:
    PatchedSSD1680 _epd;   // patched subclass instead of bare Adafruit_SSD1680
};

// #pragma once
// // ============================================================
// //  DisplayDriver.h  –  Adafruit SSD1680 e-ink display driver
// //
// //  Wraps Adafruit_SSD1680 (250×122 tri-color FeatherWing).
// //  Callers supply pre-formatted strings; this class owns all
// //  rendering details (layout, text size, colors).
// //
// //  Layout (text size 2, 12×16 px/char, 250×122 display):
// //    y=  6  datetime line  e.g. "22 May 2026 14:39:05"
// //    y= 42  latitude line  e.g. "44 12.123 N"
// //    y= 78  longitude line e.g. "122 12.123 W"
// // ============================================================
// #include "ArduinoSpi.h"
// #include <Adafruit_EPD.h>
// #include <stdint.h>

// class DisplayDriver {
// public:
//     DisplayDriver(ArduinoSpi& spi,
//                   int8_t csPin, int8_t dcPin,
//                   int8_t rstPin, int8_t sramCsPin, int8_t busyPin);

//     /// Initialise the EPD hardware.  Returns false if begin() fails.
//     bool begin();

//     /// Clear the display and draw three text lines, then trigger a
//     /// full e-ink refresh (blocks ~2–4 s while panel updates).
//     void render(const char* timeLine,
//                 const char* latLine,
//                 const char* lonLine);

// private:
//     Adafruit_SSD1680 _epd;
// };
