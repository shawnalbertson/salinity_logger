#pragma once
// ============================================================
//  SystemFsm.h  –  Top-level application finite state machine
//
//  States
//  ──────
//  BOOT      Power-on; hardware initialisation in progress.
//  RUNNING   Normal operation; scheduler and services active.
//  SLEEP     Low-power MCU sleep (future).
//  FAULT     Unrecoverable error; log and halt.
//
//  Object graph (constructed bottom-up by injection):
//
//    ArduinoUart
//       └─ GpsDriver
//    TimeService
//    GpsService(GpsDriver, TimeService, enPin)
//    Scheduler
// ============================================================
//  Object graph (constructed bottom-up by injection):
//
//    ArduinoUart
//       └─ GpsDriver
//    ArduinoSpi
//       └─ DisplayDriver
//    TimeService
//    GpsService(GpsDriver, TimeService, enPin)
//    DisplayService(DisplayDriver, GpsService, TimeService)
//    Scheduler
#include "Scheduler.h"
#include "GpsDriver.h"
#include "GpsService.h"
#include "CsvLogger.h"
#include "TimeService.h"
#include "DisplayDriver.h"
#include "DisplayService.h"
#include "ArduinoUart.h"
#include "ArduinoSpi.h"
#include "config.h"

class SystemFsm {
public:
    enum class State : uint8_t { BOOT, RUNNING, SLEEP, FAULT };

    SystemFsm();

    /// Call once from Arduino setup().
    void begin();

    /// Call from Arduino loop().
    void update();

    State state() const { return _state; }

private:
    void _enterRunning();
    void _enterFault(const char* reason);

    // ── HAL ───────────────────────────────────────────────────
    ArduinoUart  _gpsUart;         ///< Serial1 → GPS module
    ArduinoSpi   _displaySpi;      ///< hardware SPI → e-ink display

    // ── Drivers ───────────────────────────────────────────────
    GpsDriver     _gpsDriver;
    DisplayDriver _displayDriver;

    // ── Services ──────────────────────────────────────────────
    TimeService    _timeSvc;        ///< RTC + GPS time sync
    CsvLogger      _csvLogger;      ///< SD card CSV data logger
    GpsService     _gpsService;     ///< Duty-cycle FSM
    DisplayService _displayService; ///< Timed e-ink refresh

    // ── Scheduler ─────────────────────────────────────────────
    Scheduler    _scheduler;

    State _state = State::BOOT;
};
