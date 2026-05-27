#pragma once
// ============================================================
//  Logger.h  –  Unified, sink-agnostic logging subsystem
//
//  Verbosity is controlled at compile time via LOG_LEVEL and
//  the output sink via LOG_SINK (both set in platformio.ini).
//
//  Usage:
//      LOG_INFO("GPS", "Fix acquired lat=%.6f lon=%.6f", lat, lon);
//      LOG_WARN("SYS", "HDOP too high: %.1f", hdop);
//      LOG_ERROR("DRV", "UART init failed");
// ============================================================

#include <Arduino.h>

// ── Sink tokens ─────────────────────────────────────────────
#define LOG_SINK_SERIAL  1
#define LOG_SINK_SD      2
#define LOG_SINK_BOTH    3

// ── Level tokens ────────────────────────────────────────────
#define LOG_LEVEL_OFF    0
#define LOG_LEVEL_ERROR  1
#define LOG_LEVEL_WARN   2
#define LOG_LEVEL_INFO   3
#define LOG_LEVEL_DEBUG  4

// ── Defaults (overridden by platformio.ini) ─────────────────
#ifndef LOG_LEVEL
#  define LOG_LEVEL LOG_LEVEL_INFO
#endif
#ifndef LOG_SINK
#  define LOG_SINK  LOG_SINK_SERIAL
#endif

// ── Public API macros ────────────────────────────────────────
#if LOG_LEVEL >= LOG_LEVEL_ERROR
#  define LOG_ERROR(tag, fmt, ...) Logger::log(Logger::Level::ERROR, tag, fmt, ##__VA_ARGS__)
#else
#  define LOG_ERROR(tag, fmt, ...)
#endif

#if LOG_LEVEL >= LOG_LEVEL_WARN
#  define LOG_WARN(tag, fmt, ...)  Logger::log(Logger::Level::WARN,  tag, fmt, ##__VA_ARGS__)
#else
#  define LOG_WARN(tag, fmt, ...)
#endif

#if LOG_LEVEL >= LOG_LEVEL_INFO
#  define LOG_INFO(tag, fmt, ...)  Logger::log(Logger::Level::INFO,  tag, fmt, ##__VA_ARGS__)
#else
#  define LOG_INFO(tag, fmt, ...)
#endif

#if LOG_LEVEL >= LOG_LEVEL_DEBUG
#  define LOG_DEBUG(tag, fmt, ...) Logger::log(Logger::Level::DEBUG, tag, fmt, ##__VA_ARGS__)
#else
#  define LOG_DEBUG(tag, fmt, ...)
#endif

// ── Logger class ────────────────────────────────────────────
class Logger {
public:
    enum class Level : uint8_t { ERROR = 1, WARN, INFO, DEBUG };

    /// Initialise the serial sink.  Call once before any LOG_* macro.
    static void begin(uint32_t baud);

    /// Core dispatch function – prefer the macros above.
    static void log(Level level, const char* tag, const char* fmt, ...);

private:
    static const char* levelStr(Level l);
};
