#pragma once
// ============================================================
//  DisplayService.h  –  Timed e-ink display updates
//
//  Pulls the current RTC time and last accepted GPS fix every
//  CFG_DISPLAY_UPDATE_MS milliseconds, formats them, and hands
//  the result to DisplayDriver::render().
//
//  Time is converted from UTC to local time using the fixed
//  offset CFG_DISPLAY_TZ_OFFSET_S (handles day/month/year
//  rollover; does not compute DST automatically).
//
//  Coordinate format: degrees + decimal minutes (DDM)
//    Latitude:   "44 12.123 N"
//    Longitude: "122 12.123 W"
// ============================================================
#include "DisplayDriver.h"
#include "GpsService.h"
#include "TimeService.h"
#include "GpsTypes.h"
#include <stdint.h>

class DisplayService {
public:
    DisplayService(DisplayDriver& driver,
                   GpsService&    gpsSvc,
                   TimeService&   timeSvc);

    void begin();
    void update();

private:
    void _refresh();

    static GpsDateTime _applyTzOffset(GpsDateTime utc, int32_t offsetS);
    static void        _fmtDateTime(char* buf, size_t len,
                                    GpsDateTime utc, int32_t tzOffsetS);
    static void        _fmtLat(char* buf, size_t len, float lat);
    static void        _fmtLon(char* buf, size_t len, float lon);

    DisplayDriver& _driver;
    GpsService&    _gpsSvc;
    TimeService&   _timeSvc;

    uint32_t _lastRefreshMs = 0;
    bool     _ready         = false;
};
