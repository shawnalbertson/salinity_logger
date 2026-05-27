#pragma once
// ============================================================
//  GpsTypes.h  –  Plain-old-data structs for GPS information.
//
//  Kept in a separate header so that services and application
//  code can include just the types without pulling in driver
//  headers or Adafruit GPS library symbols.
// ============================================================
#include <stdint.h>

/// UTC date and time as decoded from NMEA sentences.
struct GpsDateTime {
    uint16_t year   = 0;   ///< 4-digit year (e.g. 2025)
    uint8_t  month  = 0;   ///< 1–12
    uint8_t  day    = 0;   ///< 1–31
    uint8_t  hour   = 0;   ///< 0–23
    uint8_t  minute = 0;   ///< 0–59
    uint8_t  second = 0;   ///< 0–59
};

/// Position and quality metrics from a single GPS fix.
struct GpsFix {
    bool     valid       = false;  ///< true when the fix is usable
    float    latitude    = 0.0f;   ///< decimal degrees, positive = N
    float    longitude   = 0.0f;   ///< decimal degrees, positive = E
    float    altitude_m  = 0.0f;   ///< metres above MSL
    float    speed_knots = 0.0f;
    float    course_deg  = 0.0f;
    float    hdop        = 99.9f;  ///< horizontal dilution of precision
    uint8_t  satellites  = 0;
    GpsDateTime utc;
};
