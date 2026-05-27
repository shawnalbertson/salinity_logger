// ============================================================
//  GpsService.cpp  –  GPS duty-cycle state machine
// ============================================================
#include "GpsService.h"
#include "CsvLogger.h"
#include "Logger.h"
#include "config.h"
#include <Arduino.h>

static const char* TAG = "GPS_SVC";

// ── Constructor ──────────────────────────────────────────────
GpsService::GpsService(GpsDriver& driver, TimeService& timeSvc, int16_t enPin,
                       CsvLogger* csvLogger)
    : _driver(driver), _timeSvc(timeSvc), _csvLogger(csvLogger), _enPin(enPin)
{}

// ── begin ────────────────────────────────────────────────────
void GpsService::begin() {
    if (_enPin >= 0) {
        pinMode(_enPin, OUTPUT);
        _powerOff();
        LOG_INFO(TAG, "EN pin=%d set HIGH (GPS disabled)", _enPin);  // add this
    }
    LOG_INFO(TAG,
             "GPS service ready  EN=%d  sleep=%lus  timeout=%lus"
             "  maxHDOP=%.1f  syncEvery=%u cycles",
             _enPin,
             (unsigned long)(CFG_GPS_SLEEP_DURATION_MS  / 1000),
             (unsigned long)(CFG_GPS_ACQUIRE_TIMEOUT_MS / 1000),
             CFG_GPS_MAX_HDOP,
             CFG_TIME_SYNC_INTERVAL_CYCLES);

    _enterState(State::SLEEPING);

    // To get an immediate fix on first boot, uncomment:
    // _stateEntryMs = millis() - CFG_GPS_SLEEP_DURATION_MS;
}

// ── update ───────────────────────────────────────────────────
void GpsService::update() {
    const uint32_t elapsed = millis() - _stateEntryMs;

    switch (_state) {

        case State::SLEEPING:
            if (elapsed >= CFG_GPS_SLEEP_DURATION_MS) {
                _powerOn();
                _cycleCount++;
                LOG_DEBUG(TAG, "Starting GPS cycle #%lu", (unsigned long)_cycleCount);
                _enterState(State::POWERING_UP);
            }
            break;

        case State::POWERING_UP:
            if (elapsed >= CFG_GPS_POWERUP_DELAY_MS) {
                _driver.begin(CFG_GPS_BAUD);
                _enterState(State::ACQUIRING);
            }
            break;

        case State::ACQUIRING:
            _driver.update();

            if (elapsed >= CFG_GPS_ACQUIRE_TIMEOUT_MS) {
                LOG_WARN(TAG, "Acquisition timeout (cycle #%lu, %lu s) – sleeping",
                         (unsigned long)_cycleCount,
                         (unsigned long)(elapsed / 1000));
                _powerOff();
                _enterState(State::SLEEPING);
                break;
            }

            if (_driver.state() == GpsDriver::State::FIX) {
                const GpsFix fix = _driver.lastFix();
                if (fix.valid && fix.hdop <= CFG_GPS_MAX_HDOP) {
                    _handleFix(fix);
                }
            }
            break;

        case State::FIX_ACCEPTED:
            _powerOff();
            _enterState(State::SLEEPING);
            break;
    }
}

// ── Private ──────────────────────────────────────────────────
void GpsService::_powerOn() {
    if (_enPin >= 0) digitalWrite(_enPin, LOW);
    LOG_DEBUG(TAG, "GPS module powered ON");
}

void GpsService::_powerOff() {
    if (_enPin >= 0) digitalWrite(_enPin, HIGH);
    LOG_DEBUG(TAG, "GPS module powered OFF");
}

void GpsService::_handleFix(const GpsFix& fix) {
    // Always offer the fix to TimeService first – it decides
    // whether an RTC write is due (initial sync or periodic).
    _timeSvc.onFixAccepted(fix, _cycleCount);

    // If the Swan RTC is still unsynced after that call, the GPS
    // date hasn't decoded yet (MTK almanac cold-start).  Don't
    // log data with a bad timestamp; wait for the next cycle.
    if (_timeSvc.needsSync()) {
        LOG_WARN(TAG,
                 "Cycle #%lu: fix quality OK but RTC not yet synced "
                 "(GPS date still invalid) – skipping log, sleeping",
                 (unsigned long)_cycleCount);
        _powerOff();
        _enterState(State::SLEEPING);
        return;
    }

    // RTC is valid – stamp, log, and write to SD.
    _lastAccepted = fix;
    char ts[21];
    _timeSvc.isoTimestamp(ts, sizeof(ts));

    LOG_INFO(TAG,
             "%s, Lat %.6f,  Lon %.6f, cycle #%lu",
             ts, fix.latitude,    fix.longitude, (unsigned long)_cycleCount);

    if (_csvLogger) {
        _csvLogger->logFix(fix);
    }

    _enterState(State::FIX_ACCEPTED);
}

void GpsService::_enterState(State s) {
    LOG_DEBUG(TAG, "  %s → %s", stateName(_state), stateName(s));
    _state = s;
    _stateEntryMs = millis();
}

const char* GpsService::stateName(State s) {
    switch (s) {
        case State::SLEEPING:     return "SLEEPING";
        case State::POWERING_UP:  return "POWERING_UP";
        case State::ACQUIRING:    return "ACQUIRING";
        case State::FIX_ACCEPTED: return "FIX_ACCEPTED";
        default:                  return "?";
    }
}
