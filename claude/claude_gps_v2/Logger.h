#pragma once
// ============================================================
//  Logger.h  –  Unified, sink-agnostic logging subsystem
//
//  Timestamp behaviour
//  ────────────────────
//  Before a TimeService is registered (or while the Swan RTC
//  is unsynced), log lines are prefixed with a millisecond
//  uptime counter: [   12345ms].
//  After Logger::setTimeService() is called with a synced
//  TimeService, log lines use ISO 8601 UTC:
//  [2026-05-22T14:30:00Z].
//
//  Usage:
//      Logger::begin(115200);
//      Logger::setTimeService(&timeSvc);   // call after first GPS sync
//      LOG_INFO("TAG", "value=%.2f", val);
// ============================================================

#include <Arduino.h>

// Forward-declare to avoid circular include with TimeService.h
class TimeService;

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

// ── Logger class ─────────────────────────────────────────────
class Logger {
public:
    enum class Level : uint8_t { ERROR = 1, WARN, INFO, DEBUG };

    /// Initialise the serial sink.  Call once in setup().
    static void begin(uint32_t baud);

    /// Register the TimeService so log lines use ISO 8601 UTC
    /// timestamps instead of millis().  Call after the first GPS
    /// sync (i.e. after TimeService::needsSync() becomes false).
    static void setTimeService(TimeService* ts);

    /// Core dispatch – prefer the macros above.
    static void log(Level level, const char* tag, const char* fmt, ...);

private:
    static void        _formatTimestamp(char* buf, size_t len);
    static const char* _levelStr(Level l);

    static TimeService* _timeSvc;
};
