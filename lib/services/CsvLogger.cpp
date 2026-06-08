// ============================================================
//  CsvLogger.cpp
// ============================================================
#include "CsvLogger.h"
#include "Logger.h"
#include <SD.h>
#include <Arduino.h>
#include <math.h>

static const char* TAG = "CSV_LOG";

// ── Constructor ──────────────────────────────────────────────
CsvLogger::CsvLogger(TimeService& timeSvc)
    : _timeSvc(timeSvc)
{
    _filename[0] = '\0';
}

// ── begin ────────────────────────────────────────────────────
bool CsvLogger::begin(uint8_t csPin) {
    if (!SD.begin(csPin)) {
        LOG_WARN(TAG, "SD.begin() failed – no card or bad CS pin %d", csPin);
        return false;
    }
    _ready = true;
    LOG_INFO(TAG, "SD card ready on CS pin %d", csPin);
    return true;
}

// ── logSample ────────────────────────────────────────────────
void CsvLogger::logSample() {
    if (!_ready) return;
    if (_timeSvc.needsSync()) return;
    GpsDateTime dt = _timeSvc.now();
    _checkRollover(dt);
    _writeRow();
}

// ── updateGpsFix ─────────────────────────────────────────────
void CsvLogger::updateGpsFix(const GpsFix& fix) {
    _snapshot = fix;
}

// ── updateTemperature ────────────────────────────────────────
void CsvLogger::updateTemperature(float tempC) {
    _snapshotTempC = tempC;
}

// ── updateConductivity ───────────────────────────────────────
void CsvLogger::updateConductivity(float uScm, float psu) {
    _snapshotConductivity = uScm;
    _snapshotSalinity     = psu;
}

// ── Private ──────────────────────────────────────────────────

// Opens a new file (writing its header) whenever the UTC date
// changes.  Filename format: YYMMDD.CSV  (8.3 compliant).
void CsvLogger::_checkRollover(const GpsDateTime& dt) {
    uint8_t yy = (uint8_t)(dt.year % 100);
    if (yy == _fileYY && dt.month == _fileMonth && dt.day == _fileDay) {
        return;  // same day – keep current file
    }

    snprintf(_filename, sizeof(_filename), "%02u%02u%02u.CSV",
             yy, dt.month, dt.day);

    _fileYY    = yy;
    _fileMonth = dt.month;
    _fileDay   = dt.day;

    // Write the column header once when creating a new file.
    // If this filename already exists (e.g. power cycled on the same day)
    // we append without writing a duplicate header.
    if (!SD.exists(_filename)) {
        File f = SD.open(_filename, FILE_WRITE);
        if (!f) {
            LOG_WARN(TAG, "Cannot create %s", _filename);
            return;
        }
        // ── Column header ────────────────────────────────────
        // Add future sensor columns here to match _writeRow().
        f.println("timestamp_utc,latitude_deg,longitude_deg,"
                  "temperature_c,conductivity_uScm,salinity_psu");
        f.close();
        LOG_INFO(TAG, "Created %s", _filename);
    } else {
        LOG_INFO(TAG, "Appending to existing %s", _filename);
    }
}

void CsvLogger::_writeRow() {
    File f = SD.open(_filename, FILE_WRITE);
    if (!f) {
        LOG_WARN(TAG, "SD open failed: %s", _filename);
        return;
    }

    char ts[21];
    _timeSvc.isoTimestamp(ts, sizeof(ts));

    // Sensor fields: write empty string if not yet valid (isnan check).
    char tempStr[12], ecStr[12], salStr[12];
    if (isnan(_snapshotTempC))
        tempStr[0] = '\0';
    else
        snprintf(tempStr, sizeof(tempStr), "%.3f", (double)_snapshotTempC);

    if (isnan(_snapshotConductivity))
        ecStr[0] = '\0';
    else
        snprintf(ecStr, sizeof(ecStr), "%.2f", (double)_snapshotConductivity);

    if (isnan(_snapshotSalinity))
        salStr[0] = '\0';
    else
        snprintf(salStr, sizeof(salStr), "%.4f", (double)_snapshotSalinity);

    // ── Data row ─────────────────────────────────────────────
    // Extend this format string when adding sensor columns.
    // Keep in sync with the header written in _checkRollover().
    char row[128];
    snprintf(row, sizeof(row), "%s,%.6f,%.6f,%s,%s,%s",
             ts,
             (double)_snapshot.latitude,
             (double)_snapshot.longitude,
             tempStr, ecStr, salStr);

    f.println(row);
    f.close();

    LOG_DEBUG(TAG, "%s", row);
}
