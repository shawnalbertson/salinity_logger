#pragma once
// ============================================================
//  CsvLogger.h  –  SD card CSV data logging service
//
//  One file per UTC hour.  8.3-compliant file naming:
//    YYMMDDHH.CSV
//  Examples: 26052718.CSV (2026-05-27 18:xx UTC)
//            26052719.CSV (next hour rollover)
//
//  A row is appended on every call to logFix() (or future
//  logSensorUpdate() calls).  The file is fully closed after
//  each write so spontaneous power loss never corrupts data.
//
//  CSV columns (v1):
//    timestamp_utc, latitude_deg, longitude_deg
//
//  To add a sensor column:
//    1. Add a snapshot field below (e.g. _snapshotTempC).
//    2. Add a logSensorUpdate() method that updates the field
//       and calls _writeRow().
//    3. Extend the header string and row format in CsvLogger.cpp.
// ============================================================
#include "TimeService.h"
#include "GpsTypes.h"
#include <stdint.h>

class CsvLogger {
public:
    explicit CsvLogger(TimeService& timeSvc);

    /// Initialise the SD card on the given SPI CS pin.
    /// Returns true on success; all log calls are no-ops on failure.
    bool begin(uint8_t csPin);

    /// Append one CSV row triggered by an accepted GPS fix.
    void logFix(const GpsFix& fix);

    // ── Future sensor hooks (each updates snapshot + calls _writeRow) ──
    // void logSensorUpdate(float tempC, float salinityPpt);

    bool isReady() const { return _ready; }

private:
    void _checkRollover(const GpsDateTime& dt);
    void _writeRow();

    TimeService& _timeSvc;
    bool         _ready    = false;
    uint8_t      _fileDay  = 0;
    uint8_t      _fileHour = 255;   ///< 255 = no file opened yet
    char         _filename[13];     ///< "YYMMDDHH.CSV\0" (12 chars + null)

    // ── Current data snapshot ─────────────────────────────────
    // Each log* method updates its fields then calls _writeRow().
    // Columns with no new data carry their last known value.
    GpsFix _snapshot;
    // float  _snapshotTempC  = NAN;   // future: water temperature
    // float  _snapshotSalPpt = NAN;   // future: salinity (ppt)
};
