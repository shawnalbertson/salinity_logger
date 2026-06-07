// ============================================================
//  DisplayService.cpp
// ============================================================
#include "DisplayService.h"
#include "WaterQualityService.h"
#include "Logger.h"
#include "config.h"
#include <Arduino.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static const char* TAG = "DISP_SVC";

static const char* const kMonths[] = {
    "", "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};

// ── Constructor ──────────────────────────────────────────────
DisplayService::DisplayService(DisplayDriver&       driver,
                               GpsService&          gpsSvc,
                               TimeService&         timeSvc,
                               WaterQualityService* wqSvc)
    : _driver(driver), _gpsSvc(gpsSvc), _timeSvc(timeSvc), _wqSvc(wqSvc)
{}

// ── begin ────────────────────────────────────────────────────
void DisplayService::begin() {
    _ready = _driver.begin();
    if (!_ready) {
        LOG_WARN(TAG, "Display init failed – display disabled");
        return;
    }
    LOG_INFO(TAG, "Display service ready, update every %lu s  TZ offset=%ld s",
             (unsigned long)(CFG_DISPLAY_UPDATE_MS / 1000),
             (long)CFG_DISPLAY_TZ_OFFSET_S);
    _refresh();
    _lastRefreshMs = millis();
}

// ── update ───────────────────────────────────────────────────
void DisplayService::update() {
    if (!_ready) return;
    if (millis() - _lastRefreshMs >= CFG_DISPLAY_UPDATE_MS) {
        _refresh();
        _lastRefreshMs = millis();
    }
}

// ── Private ──────────────────────────────────────────────────
void DisplayService::_refresh() {
    char timeLine[24] = {};
    char latLine[16]  = {};
    char lonLine[16]  = {};
    char tempLine[16] = {};
    char salLine[16]  = {};

    if (_timeSvc.needsSync()) {
        strncpy(timeLine, "Syncing GPS...", sizeof(timeLine) - 1);
    } else {
        _fmtDateTime(timeLine, sizeof(timeLine), _timeSvc.now(), CFG_DISPLAY_TZ_OFFSET_S);

        if (_gpsSvc.hasValidFix()) {
            const GpsFix& fix = _gpsSvc.lastAcceptedFix();
            _fmtLat(latLine, sizeof(latLine), fix.latitude);
            _fmtLon(lonLine, sizeof(lonLine), fix.longitude);
        } else {
            strncpy(latLine, "No fix", sizeof(latLine) - 1);
        }
    }

    if (_wqSvc) {
        if (_wqSvc->hasTemperature()) {
            snprintf(tempLine, sizeof(tempLine), "T: %.2f C",
                     (double)_wqSvc->temperature());
        } else {
            strncpy(tempLine, "T: ---", sizeof(tempLine) - 1);
        }
        if (_wqSvc->hasSalinity()) {
            snprintf(salLine, sizeof(salLine), "SAL:%.3f PSU",
                     (double)_wqSvc->salinity());
        } else {
            strncpy(salLine, "SAL: ---", sizeof(salLine) - 1);
        }
    }

    LOG_DEBUG(TAG, "Rendering: [%s] [%s] [%s] [%s] [%s]",
              timeLine, latLine, lonLine, tempLine, salLine);
    _driver.render(timeLine, latLine, lonLine, tempLine, salLine);
}

// ── Static helpers ───────────────────────────────────────────

GpsDateTime DisplayService::_applyTzOffset(GpsDateTime utc, int32_t offsetS) {
    int32_t totalS = (int32_t)utc.hour   * 3600
                   + (int32_t)utc.minute * 60
                   + (int32_t)utc.second
                   + offsetS;

    int32_t dayAdj = 0;
    if      (totalS <      0) { totalS += 86400; dayAdj = -1; }
    else if (totalS >= 86400) { totalS -= 86400; dayAdj =  1; }

    GpsDateTime local = utc;
    local.hour   = (uint8_t)(totalS / 3600);
    local.minute = (uint8_t)((totalS % 3600) / 60);
    local.second = (uint8_t)(totalS % 60);

    if (dayAdj == 0) return local;

    static const uint8_t kDim[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    int32_t day   = (int32_t)utc.day   + dayAdj;
    int32_t month = (int32_t)utc.month;
    int32_t year  = (int32_t)utc.year;

    auto daysIn = [&](int32_t m, int32_t y) -> uint8_t {
        uint8_t d = kDim[m];
        if (m == 2 && (y % 4 == 0) && (y % 100 != 0 || y % 400 == 0)) d = 29;
        return d;
    };

    if (day < 1) {
        if (--month < 1) { month = 12; --year; }
        day = daysIn(month, year);
    } else if (day > daysIn(month, year)) {
        day = 1;
        if (++month > 12) { month = 1; ++year; }
    }

    local.day   = (uint8_t)day;
    local.month = (uint8_t)month;
    local.year  = (uint16_t)year;
    return local;
}

void DisplayService::_fmtDateTime(char* buf, size_t len,
                                  GpsDateTime utc, int32_t tzOffsetS) {
    GpsDateTime t = _applyTzOffset(utc, tzOffsetS);
    const char* mon = (t.month >= 1 && t.month <= 12) ? kMonths[t.month] : "???";
    snprintf(buf, len, "%02u %s %04u %02u:%02u:%02u",
             t.day, mon, (unsigned)t.year,
             t.hour, t.minute, t.second);
}

void DisplayService::_fmtLat(char* buf, size_t len, float lat) {
    float a = fabsf(lat);
    int   d = (int)a;
    float m = (a - d) * 60.0f;
    snprintf(buf, len, "%d %06.3f %c", d, m, lat >= 0.0f ? 'N' : 'S');
}

void DisplayService::_fmtLon(char* buf, size_t len, float lon) {
    float a = fabsf(lon);
    int   d = (int)a;
    float m = (a - d) * 60.0f;
    snprintf(buf, len, "%d %06.3f %c", d, m, lon >= 0.0f ? 'E' : 'W');
}
