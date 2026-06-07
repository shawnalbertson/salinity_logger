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
static constexpr int16_t  CFG_GPS_EN_PIN = A5;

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
static constexpr uint16_t CFG_TIME_SYNC_INTERVAL_CYCLES = 5;

/// GPS dates outside [2024, CFG_GPS_VALID_YEAR_MAX] are treated as
/// corrupt and rejected before they can be written to the Swan RTC.
/// The MTK3339 occasionally emits a garbled date (~35 years ahead)
/// due to a GPS-week-rollover firmware artifact.  The 3rd GPS week
/// rollover is November 20, 2038; advance this constant before
/// deploying past that date.
static constexpr uint16_t CFG_GPS_VALID_YEAR_MAX = 2038;

// ── Serial monitor ──────────────────────────────────────────
static constexpr uint32_t CFG_SERIAL_BAUD = 115200;

/// How long (ms) to wait for USB-serial to enumerate on boot.
static constexpr uint32_t CFG_SERIAL_TIMEOUT_MS = 3000;

// ── E-ink display (Adafruit 2.13" HD Tri-Color, SSD1680) ────
/// SPI pin assignments for the FeatherWing (hardware SPI bus).
/// ECS and DC are fixed by the FeatherWing PCB layout.
/// RST and SRAM_CS are not present on the HD variant (set -1).
/// BUSY is not connected to a Feather header pin (set -1 to use
/// a fixed stabilisation delay instead).
static constexpr int8_t   CFG_DISPLAY_CS_PIN    =   9;
static constexpr int8_t   CFG_DISPLAY_DC_PIN    =  10;
static constexpr int8_t   CFG_DISPLAY_RST_PIN   =  -1;   // tied to MCU reset
static constexpr int8_t   CFG_DISPLAY_SRAM_CS   =  -1;   // HD variant has no SRAM chip
static constexpr int8_t   CFG_DISPLAY_BUSY_PIN  =  -1;   // not wired to header

/// How often (ms) to push fresh data to the display.
/// E-ink refresh takes ~2–4 s; keep this well above that.
static constexpr uint32_t CFG_DISPLAY_UPDATE_MS = 60000; // 60 seconds

/// Fixed UTC offset applied to RTC time before display.
/// Does NOT automatically adjust for DST – change manually.
/// Alaska Standard Time (AKST) = UTC−9
/// Alaska Daylight Time (AKDT) = UTC−8
static constexpr int32_t  CFG_DISPLAY_TZ_OFFSET_S = 0; //-9 * 3600; // AKST

// ── SD card / CSV logging ────────────────────────────────────
/// SPI chip-select pin for the SD card on the e-ink FeatherWing.
/// The 2.13" HD FeatherWing routes SD_CS to Feather pin 5.
/// (Pin 6 is SRAM_CS on older variants — not present on the HD board.)
static constexpr uint8_t  CFG_SD_CS_PIN  = 5;

/// Set to true to enable SD card CSV logging.
static constexpr bool     CFG_SD_ENABLE  = true;

/// CSV logging is event-driven: one row is written per accepted GPS
/// fix (and per future sensor update).  The effective cadence is
/// therefore controlled by CFG_GPS_SLEEP_DURATION_MS above.

// ── System timing ───────────────────────────────────────────
/// Main scheduler tick period (ms).
static constexpr uint32_t CFG_TICK_MS = 100;

// ── Atlas Scientific EZO-RTD (temperature, I2C) ─────────────
/// Set to true to enable the EZO-RTD temperature sensor.
static constexpr bool     CFG_WQ_ENABLE              = true;

/// 7-bit I2C address of the EZO-RTD circuit (factory default 0x66).
/// Change with the Atlas Scientific I2C address command or Tentacle Shield.
static constexpr uint8_t  CFG_RTD_I2C_ADDR           = 0x66;

/// How often to sample temperature from the EZO-RTD.
/// Each reading takes ~600 ms of I2C processing time (non-blocking).
static constexpr uint32_t CFG_RTD_SAMPLE_INTERVAL_MS = 30000;

// ── Atlas Scientific EZO-EC (conductivity/salinity, I2C) ────
/// 7-bit I2C address of the EZO-EC circuit (factory default 0x64).
static constexpr uint8_t  CFG_EC_I2C_ADDR            = 0x64;

/// How often to sample conductivity.  Each EC cycle first takes a
/// fresh RTD reading for temperature compensation, so the actual
/// pipeline per EC sample is ~1.5 s of I2C time (non-blocking).
/// Keep this >= CFG_RTD_SAMPLE_INTERVAL_MS for sensible operation.
static constexpr uint32_t CFG_EC_SAMPLE_INTERVAL_MS  = 30000;
