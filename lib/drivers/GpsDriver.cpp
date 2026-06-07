// ============================================================
//  GpsDriver.cpp
// ============================================================
#include "GpsDriver.h"
#include "Logger.h"
#include <Arduino.h>

static const char* TAG = "GPS_DRV";

// ── Constructor ──────────────────────────────────────────────
// Adafruit_GPS is constructed with the real HardwareSerial*
// extracted from our ArduinoUart wrapper.  This is the only
// place in the driver that touches a concrete serial type.
GpsDriver::GpsDriver(ArduinoUart& uart, uint8_t updateHz)
    : _uart(uart), _updateHz(updateHz),
      _gps(&uart.serial())   // Adafruit_GPS takes HardwareSerial*
{}

// ── begin ────────────────────────────────────────────────────
void GpsDriver::begin(uint32_t baud) {
    _uart.begin(baud);
    _gps.begin(baud);
    _gps.fix = false;   // discard any fix state carried over from the previous power cycle
    _configure();
    _state = State::ACQUIRING;
    LOG_INFO(TAG, "GPS driver started at %lu baud, %u Hz",
             (unsigned long)baud, _updateHz);
}

// ── update ───────────────────────────────────────────────────
void GpsDriver::update() {
    // _gps.read() pulls one byte from the HardwareSerial buffer,
    // feeds it to the internal NMEA parser, and returns the char.
    // Call it until the hardware buffer is drained; when a complete
    // sentence arrives, newNMEAreceived() becomes true.
    while (_uart.available()) {
        _gps.read();  // ingest byte; parser runs internally
    }

    if (_gps.newNMEAreceived()) {
        // parse() returns false on checksum failure – log but continue.
        // LOG_DEBUG("GPS_RAW", "%s", _gps.lastNMEA());
        if (!_gps.parse(_gps.lastNMEA())) {
            LOG_DEBUG(TAG, "NMEA parse failed (checksum?)");
        }
    }

    // Advance state machine.
    const bool hasFix = _gps.fix;
    switch (_state) {
        case State::INIT:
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
    // latitudeDegrees / longitudeDegrees are already signed by Adafruit_GPS
    // (negative for S / W).  No direction multiplication needed.
    _fix.latitude     = _gps.latitudeDegrees;
    _fix.longitude    = _gps.longitudeDegrees;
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
    switch (_updateHz) {
        case 5:  _gps.sendCommand(PMTK_SET_NMEA_UPDATE_5HZ);  break;
        case 10: _gps.sendCommand(PMTK_SET_NMEA_UPDATE_10HZ); break;
        default: _gps.sendCommand(PMTK_SET_NMEA_UPDATE_1HZ);  break;
    }
    // _gps.sendCommand(PMTK_SET_NMEA_OUTPUT_RMCGGA);
    _gps.sendCommand(PMTK_SET_NMEA_OUTPUT_RMCONLY);
    //_gps.sendCommand(PGCMD_NOANTENNA);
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
