// ============================================================
//  TimeService.cpp
// ============================================================
#include "TimeService.h"
#include "Logger.h"
#include "config.h"
#include <Arduino.h>
#include <stdio.h>

static const char* TAG = "TIME_SVC";

// ── Constructor ──────────────────────────────────────────────
TimeService::TimeService()
    : _rtc(STM32RTC::getInstance())
{}

// ── begin ────────────────────────────────────────────────────
void TimeService::begin() {
    // false = preserve stored time across resets (no hard reset).
    _rtc.begin(/*resetTime=*/false);

    if (_rtcLooksValid()) {
        _state = SyncState::SYNCED;
        char buf[21];
        LOG_INFO(TAG, "Swan RTC restored: %s  [awaiting GPS re-sync in %u cycles]",
                 isoTimestamp(buf, sizeof(buf)),
                 CFG_TIME_SYNC_INTERVAL_CYCLES);
    } else {
        _state = SyncState::UNSYNCED;
        LOG_WARN(TAG,
                 "Swan RTC not set (no VBAT?) – GPS sync required before logging");
    }
}

// ── onFixAccepted ────────────────────────────────────────────
void TimeService::onFixAccepted(const GpsFix& fix, uint32_t cycleNum) {
    if (fix.utc.year < 2024) {
        // GPS date not yet decoded (almanac cold-start lag).
        // Keep waiting; don't corrupt the RTC with a bogus date.
        LOG_WARN(TAG, "GPS fix has invalid date (%04u) – skipping RTC sync",
                 fix.utc.year);
        return;
    }

    const bool initialSync  = (_state == SyncState::UNSYNCED);
    const bool periodicSync = (CFG_TIME_SYNC_INTERVAL_CYCLES > 0) &&
                              (cycleNum - _lastSyncCycle >= CFG_TIME_SYNC_INTERVAL_CYCLES);

    if (initialSync || periodicSync) {
        _writeRtc(fix);
        _lastSyncCycle = cycleNum;

        char buf[21];
        LOG_INFO(TAG, "Swan RTC synced from GPS: %s  [cycle=%lu, %s]",
                 isoTimestamp(buf, sizeof(buf)),
                 (unsigned long)cycleNum,
                 initialSync ? "initial" : "periodic");

        _state = SyncState::SYNCED;
    }
}

// ── now ──────────────────────────────────────────────────────
GpsDateTime TimeService::now() const {
    GpsDateTime t;
    t.hour   = _rtc.getHours();
    t.minute = _rtc.getMinutes();
    t.second = _rtc.getSeconds();
    t.day    = _rtc.getDay();
    t.month  = _rtc.getMonth();
    t.year   = static_cast<uint16_t>(_rtc.getYear() + 2000);
    return t;
}

// ── isoTimestamp ─────────────────────────────────────────────
char* TimeService::isoTimestamp(char* buf, size_t len) const {
    GpsDateTime t = now();
    snprintf(buf, len, "%04u-%02u-%02uT%02u:%02u:%02uZ",
             t.year, t.month, t.day,
             t.hour, t.minute, t.second);
    return buf;
}

// ── Private ──────────────────────────────────────────────────
void TimeService::_writeRtc(const GpsFix& fix) {
    _rtc.setTime(fix.utc.hour, fix.utc.minute, fix.utc.second);
    _rtc.setDate(
        /*weekday=*/0,
        fix.utc.day,
        fix.utc.month,
        static_cast<uint8_t>(fix.utc.year - 2000)
    );
}

bool TimeService::_rtcLooksValid() const {
    // Year 0 (stored as 0 in STM32RTC = 2000) is the cold-start
    // default.  Any year ≥ 2024 indicates a previous valid sync.
    return (static_cast<uint16_t>(_rtc.getYear() + 2000) >= 2024);
}
