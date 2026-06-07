#pragma once
// ============================================================
//  DisplayDriver.h  –  Adafruit SSD1680 e-ink display driver
//
//  Wraps Adafruit_SSD1680 (296×128 monochrome grayscale).
//  Callers supply pre-formatted strings; this class owns all
//  rendering details (layout, text size, colors, art).
//
//  The 296×128 panel uses the SSD1680 controller's full gate
//  range (128 rows), so no gate-offset patching is needed.
//
//  Layout (text size 2, 12×16 px/char, 296×128 display):
//    y=  8  datetime       "22 May 2026 14:39:05"
//    y= 32  latitude       "44 12.123 N"
//    y= 56  longitude      "122 12.123 W"
//    y= 80  temperature    "T: 4.512 C"
//    y=104  salinity       "SAL: 35.123 PSU"
//    x=246  vertical dividing line
//    x=250..293, y=4..123  sockeye salmon silhouette
// ============================================================
#include "ArduinoSpi.h"
#include <Adafruit_EPD.h>
#include <stdint.h>

class DisplayDriver {
public:
    DisplayDriver(ArduinoSpi& spi,
                  int8_t csPin, int8_t dcPin,
                  int8_t rstPin, int8_t sramCsPin, int8_t busyPin);

    /// Initialise the EPD hardware.  Returns false if begin() fails.
    bool begin();

    /// Clear the display, draw five data lines and the salmon
    /// silhouette, then trigger a full refresh (blocks ~2-4 s).
    /// Pass "" to leave a line blank.
    void render(const char* timeLine,
                const char* latLine,
                const char* lonLine,
                const char* tempLine,
                const char* salLine);

private:
    /// Draw a vertical sockeye salmon silhouette (head up, tail down)
    /// in a 44×120 px bounding box with top-left at (sx, sy).
    void _drawSalmon(int16_t sx, int16_t sy);

    Adafruit_SSD1680 _epd;
};
