// ============================================================
//  Logger.cpp
// ============================================================
#include "Logger.h"
#include "TimeService.h"   // full definition needed for isoTimestamp()
#include <stdarg.h>

// Static member definition
TimeService* Logger::_timeSvc = nullptr;

// ── begin ────────────────────────────────────────────────────
void Logger::begin(uint32_t baud) {
#if (LOG_SINK == LOG_SINK_SERIAL) || (LOG_SINK == LOG_SINK_BOTH)
    Serial.begin(baud);
    uint32_t t0 = millis();
    while (!Serial && (millis() - t0 < 3000)) { delay(10); }
#endif
}

// ── setTimeService ───────────────────────────────────────────
void Logger::setTimeService(TimeService* ts) {
    _timeSvc = ts;
}

// ── log ──────────────────────────────────────────────────────
void Logger::log(Level level, const char* tag, const char* fmt, ...) {
    char payload[192];
    va_list args;
    va_start(args, fmt);
    vsnprintf(payload, sizeof(payload), fmt, args);
    va_end(args);

    char ts[24];
    _formatTimestamp(ts, sizeof(ts));

    char line[288];
    snprintf(line, sizeof(line), "[%s][%5s][%-8s] %s",
             ts, _levelStr(level), tag, payload);

#if (LOG_SINK == LOG_SINK_SERIAL) || (LOG_SINK == LOG_SINK_BOTH)
    Serial.println(line);
#endif
#if (LOG_SINK == LOG_SINK_SD) || (LOG_SINK == LOG_SINK_BOTH)
    // SDLogger::writeLine(line);
#endif
}

// ── Private ──────────────────────────────────────────────────
void Logger::_formatTimestamp(char* buf, size_t len) {
    if (_timeSvc && !_timeSvc->needsSync()) {
        // Synced RTC available → ISO 8601 UTC
        _timeSvc->isoTimestamp(buf, len);
    } else {
        // No RTC yet → millisecond uptime counter
        snprintf(buf, len, "%8lums", (unsigned long)millis());
    }
}

const char* Logger::_levelStr(Level l) {
    switch (l) {
        case Level::ERROR: return "ERROR";
        case Level::WARN:  return "WARN ";
        case Level::INFO:  return "INFO ";
        case Level::DEBUG: return "DEBUG";
        default:           return "?????";
    }
}
