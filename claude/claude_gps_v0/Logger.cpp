// ============================================================
//  Logger.cpp
// ============================================================
#include "Logger.h"
#include <stdarg.h>

// ── Serial sink ─────────────────────────────────────────────
void Logger::begin(uint32_t baud) {
#if (LOG_SINK == LOG_SINK_SERIAL) || (LOG_SINK == LOG_SINK_BOTH)
    Serial.begin(baud);
    // Give the USB-CDC port a moment to enumerate on the host.
    uint32_t t0 = millis();
    while (!Serial && (millis() - t0 < 3000)) { delay(10); }
#endif
    // Future: initialise SD sink here if LOG_SINK_SD is selected.
}

// ── Core dispatch ────────────────────────────────────────────
void Logger::log(Level level, const char* tag, const char* fmt, ...) {
    // Build the formatted payload into a small stack buffer.
    char payload[192];
    va_list args;
    va_start(args, fmt);
    vsnprintf(payload, sizeof(payload), fmt, args);
    va_end(args);

    // Compose the full line:  [timestamp][LEVEL][tag] payload
    char line[256];
    snprintf(line, sizeof(line), "[%8lu][%5s][%-8s] %s",
             (unsigned long)millis(), levelStr(level), tag, payload);

#if (LOG_SINK == LOG_SINK_SERIAL) || (LOG_SINK == LOG_SINK_BOTH)
    Serial.println(line);
#endif

#if (LOG_SINK == LOG_SINK_SD) || (LOG_SINK == LOG_SINK_BOTH)
    // Stub – wire up SD file writes here in a future iteration.
    // SDLogger::writeLine(line);
#endif
}

// ── Helpers ─────────────────────────────────────────────────
const char* Logger::levelStr(Level l) {
    switch (l) {
        case Level::ERROR: return "ERROR";
        case Level::WARN:  return "WARN ";
        case Level::INFO:  return "INFO ";
        case Level::DEBUG: return "DEBUG";
        default:           return "?????";
    }
}
