// ============================================================
//  CsvLogger.cpp
// ============================================================
#include "CsvLogger.h"
#include "Logger.h"
#include <SD.h>
#include <Arduino.h>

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

// ── logFix ───────────────────────────────────────────────────
void CsvLogger::logFix(const GpsFix& fix) {
    if (!_ready) return;
    _snapshot = fix;
    GpsDateTime dt = _timeSvc.now();
    _checkRollover(dt);
    _writeRow();
}

// ── Private ──────────────────────────────────────────────────

// Opens a new file (writing its header) whenever the UTC hour
// changes.  Filename format: YYMMDDHH.CSV  (8.3 compliant).
void CsvLogger::_checkRollover(const GpsDateTime& dt) {
    if (dt.hour == _fileHour && dt.day == _fileDay) {
        return;  // same hour – keep current file
    }

    // Two-digit year: e.g. 2026 → 26
    uint8_t yy = (uint8_t)(dt.year % 100);
    snprintf(_filename, sizeof(_filename), "%02u%02u%02u%02u.CSV",
             yy, dt.month, dt.day, dt.hour);

    _fileHour = dt.hour;
    _fileDay  = dt.day;

    // Write the column header once when creating a new file.
    // If the card already has this filename (e.g. same hour after
    // a quick power cycle) we append without a duplicate header.
    if (!SD.exists(_filename)) {
        File f = SD.open(_filename, FILE_WRITE);
        if (!f) {
            LOG_WARN(TAG, "Cannot create %s", _filename);
            return;
        }
        // ── Column header ────────────────────────────────────
        // Add future sensor columns here to match _writeRow().
        f.println("timestamp_utc,latitude_deg,longitude_deg");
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

    // ── Data row ─────────────────────────────────────────────
    // Extend this format string when adding sensor columns.
    // Keep in sync with the header written in _checkRollover().
    char row[96];
    snprintf(row, sizeof(row), "%s,%.6f,%.6f",
             ts,
             _snapshot.latitude,
             _snapshot.longitude);

    f.println(row);
    f.close();

    LOG_DEBUG(TAG, "%s", row);
}
