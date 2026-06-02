#pragma once
// ============================================================
//  CsvLogger.h  –  SD card CSV data logging service
//
//  One file per UTC hour.  8.3-compliant file naming:
//    YYMMDDHH.CSV
//  Examples: 26052718.CSV (2026-05-27 18:xx UTC)
//            26052719.CSV (next hour rollover)
//
//  Rows are written on every accepted GPS fix.  Sensor snapshot
//  fields carry their most recent value into every row; callers
//  update them independently at their own sampling rates.
//
//  CSV columns (v2):
//    timestamp_utc, latitude_deg, longitude_deg,
//    temperature_c, conductivity_uScm, salinity_psu
//
//  Sensor fields are written as empty strings until the first
//  valid reading arrives, so CSV consumers should treat empty
//  as NaN.
// ============================================================
#include "TimeService.h"
#include "GpsTypes.h"
#include <stdint.h>
#include <math.h>

class CsvLogger {
public:
    explicit CsvLogger(TimeService& timeSvc);

    /// Initialise the SD card on the given SPI CS pin.
    /// Returns true on success; all log calls are no-ops on failure.
    bool begin(uint8_t csPin);

    /// Append one CSV row triggered by an accepted GPS fix.
    /// Always includes the latest sensor snapshot.
    void logFix(const GpsFix& fix);

    /// Update the temperature snapshot (called by WaterQualityService).
    void updateTemperature(float tempC);

    /// Update the conductivity / salinity snapshot.
    void updateConductivity(float uScm, float psu);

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
    // logFix() updates position; updateTemperature/Conductivity update
    // sensor fields.  _writeRow() combines all of them into one row.
    GpsFix _snapshot;
    float  _snapshotTempC        = NAN;
    float  _snapshotConductivity = NAN;
    float  _snapshotSalinity     = NAN;
};
