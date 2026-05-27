#pragma once
// ============================================================
//  config.h  –  Swan Blues Ocean Sensing Platform
//  Central configuration file.  All tuneable parameters live
//  here so that no magic numbers are scattered through the
//  source tree.
// ============================================================

// ── GPS hardware ────────────────────────────────────────────
/// Baud rate of the hardware serial port connected to the GPS.
static constexpr uint32_t CFG_GPS_BAUD = 9600;

/// NMEA update rate sent to the module (1 / 5 / 10 Hz).
static constexpr uint8_t  CFG_GPS_UPDATE_HZ = 1;

/// Minimum acceptable HDOP (horizontal dilution of precision).
/// Fixes with HDOP above this value are discarded.
static constexpr float    CFG_GPS_MAX_HDOP = 2.5f;

/// Arduino digital pin connected to the GPS FeatherWing EN pin.
/// EN is active-LOW: drive LOW to power the module on,
/// drive HIGH to cut power.  Set to -1 to disable (always on).
static constexpr int8_t   CFG_GPS_EN_PIN = A5;

/// Time (ms) to wait after asserting EN before opening UART.
/// The MTK3339 needs ~100 ms to stabilise after power-up.
static constexpr uint32_t CFG_GPS_POWERUP_DELAY_MS = 150;

// ── GPS duty cycling ────────────────────────────────────────
/// How long the GPS stays powered off between acquisition
/// windows.  Primary knob for average system power.
static constexpr uint32_t CFG_GPS_SLEEP_DURATION_MS = 60000;

/// Maximum time (ms) to wait for an acceptable fix before
/// giving up and returning to sleep (bad-sky guard).
static constexpr uint32_t CFG_GPS_ACQUIRE_TIMEOUT_MS = 90000;

// ── Time synchronisation ────────────────────────────────────
/// The GPS FeatherWing has its own coin-cell-backed RTC on the
/// MTK33x9.  The Swan has no VBAT, so its RTC is only valid
/// after receiving a sync from the GPS.
///
/// On boot, if the Swan RTC looks unset (year < 2024), all
/// fixes are consumed for time sync until the RTC is valid.
/// After that, re-sync happens every N GPS power cycles.
/// Set to 1 to sync on every cycle; set to 0 to never re-sync
/// after the initial boot sync (not recommended for long
/// deployments where clock drift matters).
static constexpr uint16_t CFG_TIME_SYNC_INTERVAL_CYCLES = 10;

// ── Serial monitor ──────────────────────────────────────────
static constexpr uint32_t CFG_SERIAL_BAUD = 115200;

/// How long (ms) to wait for USB-serial to enumerate on boot.
static constexpr uint32_t CFG_SERIAL_TIMEOUT_MS = 3000;

// ── SD card (future) ────────────────────────────────────────
static constexpr uint8_t CFG_SD_CS_PIN = 4;

// ── System timing ───────────────────────────────────────────
/// Main scheduler tick period (ms).
static constexpr uint32_t CFG_TICK_MS = 100;
