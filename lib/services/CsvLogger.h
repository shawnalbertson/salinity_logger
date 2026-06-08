#pragma once
// ============================================================
//  CsvLogger.h  –  SD card CSV data logging service
//
//  One file per UTC day.  8.3-compliant file naming:
//    YYMMDD.CSV
//  Examples: 260527.CSV (2026-05-27 UTC)
//            260528.CSV (next day rollover)
//
//  logSample() is called by the scheduler at CFG_SAMPLE_INTERVAL_MS
//  and writes one row combining the latest GPS, T, and EC snapshots.
//  The file is fully closed after each write so spontaneous power
//  loss never corrupts data.
//
//  CSV columns:
//    timestamp_utc, latitude_deg, longitude_deg,
//    temperature_c, conductivity_uScm, salinity_psu
//
//  Sensor and GPS fields are written as empty strings until the
//  first valid reading arrives; CSV consumers should treat empty
//  as NaN.  Logging starts as soon as the RTC holds a valid time
//  (restored from a prior session); no GPS fix is required.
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

    /// Append one CSV row (called by the scheduler at CFG_SAMPLE_INTERVAL_MS).
    /// Uses the latest GPS, temperature, and conductivity snapshots.
    /// No-op if the SD is not ready or the RTC is still unsynced.
    void logSample();

    /// Update the GPS position snapshot (called by GpsService on fix).
    /// Does NOT write a row – position is included in the next logSample().
    void updateGpsFix(const GpsFix& fix);

    /// Update the temperature snapshot (called by WaterQualityService).
    void updateTemperature(float tempC);

    /// Update the conductivity / salinity snapshot.
    void updateConductivity(float uScm, float psu);

    bool isReady() const { return _ready; }

private:
    void _checkRollover(const GpsDateTime& dt);
    void _writeRow();

    TimeService& _timeSvc;
    bool         _ready      = false;
    uint8_t      _fileYY     = 0;    ///< 0 = no file opened yet (valid years are > 0)
    uint8_t      _fileMonth  = 0;
    uint8_t      _fileDay    = 0;
    char         _filename[13];      ///< "YYMMDD.CSV\0" (10 chars + null)

    // ── Current data snapshot ─────────────────────────────────
    // updateGpsFix() updates position; updateTemperature/Conductivity update
    // sensor fields.  logSample() / _writeRow() combines them into one row.
    GpsFix _snapshot;
    float  _snapshotTempC        = NAN;
    float  _snapshotConductivity = NAN;
    float  _snapshotSalinity     = NAN;
};
