#pragma once
// ============================================================
//  DisplayService.h  –  Timed e-ink display updates
//
//  Pulls the current RTC time, last accepted GPS fix, and
//  latest water quality readings every CFG_DISPLAY_UPDATE_MS
//  milliseconds, formats them, and hands the result to
//  DisplayDriver::render().
//
//  Time is converted from UTC to local time using the fixed
//  offset CFG_DISPLAY_TZ_OFFSET_S.
//
//  Coordinate format: degrees + decimal minutes (DDM)
//    Latitude:   "44 12.123 N"
//    Longitude: "122 12.123 W"
//
//  Water quality (when WaterQualityService* is non-null):
//    Temperature: "T: 4.512 C"
//    Salinity:    "SAL: 35.123 PSU"
// ============================================================
#include "DisplayDriver.h"
#include "GpsService.h"
#include "TimeService.h"
#include "GpsTypes.h"
#include <stdint.h>

class WaterQualityService;  // forward-declaration

class DisplayService {
public:
    DisplayService(DisplayDriver&        driver,
                   GpsService&           gpsSvc,
                   TimeService&          timeSvc,
                   WaterQualityService*  wqSvc = nullptr);

    void begin();
    void update();

private:
    void _refresh();

    static GpsDateTime _applyTzOffset(GpsDateTime utc, int32_t offsetS);
    static void        _fmtDateTime(char* buf, size_t len,
                                    GpsDateTime utc, int32_t tzOffsetS);
    static void        _fmtLat(char* buf, size_t len, float lat);
    static void        _fmtLon(char* buf, size_t len, float lon);

    DisplayDriver&       _driver;
    GpsService&          _gpsSvc;
    TimeService&         _timeSvc;
    WaterQualityService* _wqSvc;

    uint32_t _lastRefreshMs = 0;
    bool     _ready         = false;
};
