// ============================================================
//  GpsDriver.cpp
// ============================================================
#include "GpsDriver.h"
#include "Logger.h"
#include <Arduino.h>

static const char* TAG = "GPS_DRV";

// ── Constructor ──────────────────────────────────────────────
// Adafruit_GPS requires a Stream*.  ArduinoUart wraps
// HardwareSerial which IS-A Stream, but our IUart abstraction
// is minimal.  We pass a dummy Stream* here and let begin()
// re-initialise; the parser only needs begin() to lock onto
// the stream.  For production use the overload that accepts a
// HardwareSerial* directly is cleaner – see notes in README.
GpsDriver::GpsDriver(IUart& uart, uint8_t updateHz)
    : _uart(uart), _updateHz(updateHz),
      _gps(reinterpret_cast<HardwareSerial*>(nullptr))
{}

// ── begin ────────────────────────────────────────────────────
void GpsDriver::begin(uint32_t baud) {
    _uart.begin(baud);
    _gps.begin(baud);   // re-point the parser at the real stream
    _configure();
    _state = State::ACQUIRING;
    LOG_INFO(TAG, "GPS driver started at %lu baud, %u Hz", baud, _updateHz);
}

// ── update ───────────────────────────────────────────────────
void GpsDriver::update() {
    // Drain all available bytes into the parser.
    while (_uart.available()) {
        char c = static_cast<char>(_uart.read());
        if (_gps.encode(c) && _gps.newNMEAreceived()) {
            _gps.parse(_gps.lastNMEA());
        }
    }

    // Advance state machine.
    const bool hasFix = _gps.fix;
    switch (_state) {
        case State::INIT:
            // begin() transitions us out of INIT; nothing to do here.
            break;

        case State::ACQUIRING:
            if (hasFix) {
                _applyFix();
                _state = State::FIX;
                LOG_INFO(TAG, "Fix acquired (sats=%u HDOP=%.1f)",
                         _fix.satellites, _fix.hdop);
            }
            break;

        case State::FIX:
            if (hasFix) {
                _applyFix();
            } else {
                _fix.valid = false;
                _state = State::LOST;
                LOG_WARN(TAG, "Fix lost");
            }
            break;

        case State::LOST:
            if (hasFix) {
                _applyFix();
                _state = State::FIX;
                LOG_INFO(TAG, "Fix re-acquired");
            }
            break;
    }
}

// ── Private helpers ──────────────────────────────────────────
void GpsDriver::_applyFix() {
    _fix.valid        = true;
    _fix.latitude     = _gps.latitudeDegrees  * (_gps.lat == 'N' ? 1.0f : -1.0f);
    _fix.longitude    = _gps.longitudeDegrees * (_gps.lon == 'E' ? 1.0f : -1.0f);
    _fix.altitude_m   = _gps.altitude;
    _fix.speed_knots  = _gps.speed;
    _fix.course_deg   = _gps.angle;
    _fix.hdop         = _gps.HDOP;
    _fix.satellites   = _gps.satellites;

    _fix.utc.year     = _gps.year + 2000;
    _fix.utc.month    = _gps.month;
    _fix.utc.day      = _gps.day;
    _fix.utc.hour     = _gps.hour;
    _fix.utc.minute   = _gps.minute;
    _fix.utc.second   = _gps.seconds;
}

void GpsDriver::_configure() {
    // Set NMEA output rate.
    switch (_updateHz) {
        case 5:  _gps.sendCommand(PMTK_SET_NMEA_UPDATE_5HZ);  break;
        case 10: _gps.sendCommand(PMTK_SET_NMEA_UPDATE_10HZ); break;
        default: _gps.sendCommand(PMTK_SET_NMEA_UPDATE_1HZ);  break;
    }
    // Request only RMC + GGA sentences to reduce parse overhead.
    _gps.sendCommand(PMTK_SET_NMEA_OUTPUT_RMCGGA);
    // Disable antenna status queries (not needed for basic operation).
    _gps.sendCommand(PGCMD_NOANTENNA);
}

const char* GpsDriver::stateName(State s) {
    switch (s) {
        case State::INIT:      return "INIT";
        case State::ACQUIRING: return "ACQUIRING";
        case State::FIX:       return "FIX";
        case State::LOST:      return "LOST";
        default:               return "UNKNOWN";
    }
}
