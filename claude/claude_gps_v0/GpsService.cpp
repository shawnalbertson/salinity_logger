// ============================================================
//  GpsService.cpp
// ============================================================
#include "GpsService.h"
#include "Logger.h"
#include "config.h"
#include <Arduino.h>

static const char* TAG = "GPS_SVC";

// ── Constructor ──────────────────────────────────────────────
GpsService::GpsService(GpsDriver& driver) : _driver(driver) {}

// ── begin ────────────────────────────────────────────────────
void GpsService::begin() {
    LOG_INFO(TAG, "GPS service ready (sample interval %lu ms, max HDOP %.1f)",
             (unsigned long)CFG_GPS_SAMPLE_INTERVAL_MS,
             CFG_GPS_MAX_HDOP);
}

// ── update ───────────────────────────────────────────────────
void GpsService::update() {
    // Always feed the driver so the NMEA parser stays current.
    _driver.update();

    const uint32_t now = millis();
    if (now - _lastSampleMs < CFG_GPS_SAMPLE_INTERVAL_MS) {
        return;  // Not yet time to sample
    }
    _lastSampleMs = now;

    const GpsFix fix = _driver.lastFix();

    if (!fix.valid) {
        LOG_DEBUG(TAG, "No fix yet (state=%s)",
                  GpsDriver::stateName(_driver.state()));
        return;
    }

    if (fix.hdop > CFG_GPS_MAX_HDOP) {
        LOG_WARN(TAG, "Fix rejected – HDOP %.1f > %.1f (sats=%u)",
                 fix.hdop, CFG_GPS_MAX_HDOP, fix.satellites);
        return;
    }

    _lastAccepted = fix;
    _logFix(fix);
}

// ── Private ──────────────────────────────────────────────────
void GpsService::_logFix(const GpsFix& fix) {
    LOG_INFO(TAG,
             "UTC %04u-%02u-%02u %02u:%02u:%02u | "
             "Lat %.6f  Lon %.6f  Alt %.1fm | "
             "Spd %.1fkn  Crs %.1fdeg | "
             "Sats %u  HDOP %.1f",
             fix.utc.year, fix.utc.month,  fix.utc.day,
             fix.utc.hour, fix.utc.minute, fix.utc.second,
             fix.latitude,   fix.longitude,   fix.altitude_m,
             fix.speed_knots, fix.course_deg,
             fix.satellites,  fix.hdop);
}
