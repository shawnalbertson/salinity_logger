#pragma once
// ============================================================
//  config.h  –  Swan Blues Ocean Sensing Platform
//  Central configuration file.  All tuneable parameters live
//  here so that no magic numbers are scattered through the
//  source tree.
// ============================================================

// ── GPS ─────────────────────────────────────────────────────
/// How often the application layer requests a GPS fix (ms).
/// The driver will return a cached fix if a new one is not yet
/// available; set to 0 to poll as fast as the NMEA stream allows.
static constexpr uint32_t CFG_GPS_SAMPLE_INTERVAL_MS = 5000;

/// Baud rate of the hardware serial port connected to the GPS.
static constexpr uint32_t CFG_GPS_BAUD = 9600;

/// NMEA update rate sent to the module (1 / 5 / 10 Hz).
static constexpr uint8_t  CFG_GPS_UPDATE_HZ = 1;

/// Minimum acceptable HDOP (horizontal dilution of precision).
/// Fixes with HDOP above this value are flagged as low-quality.
static constexpr float    CFG_GPS_MAX_HDOP = 5.0f;

// ── Serial monitor ──────────────────────────────────────────
static constexpr uint32_t CFG_SERIAL_BAUD = 115200;

/// How long (ms) to wait for the USB-serial port to enumerate
/// before continuing boot.
static constexpr uint32_t CFG_SERIAL_TIMEOUT_MS = 3000;

// ── SD card (future) ────────────────────────────────────────
/// SPI chip-select pin for the SD card (set to the correct pin
/// for your board; unused until the SD log sink is enabled).
static constexpr uint8_t CFG_SD_CS_PIN = 4;

// ── System timing ───────────────────────────────────────────
/// Main scheduler tick period (ms).  All periodic tasks run as
/// multiples of this value.
static constexpr uint32_t CFG_TICK_MS = 100;
