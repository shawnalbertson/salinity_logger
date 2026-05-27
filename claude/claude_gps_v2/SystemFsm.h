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
#include "Scheduler.h"
#include "GpsDriver.h"
#include "GpsService.h"
#include "TimeService.h"
#include "ArduinoUart.h"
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
    ArduinoUart  _gpsUart;      ///< Serial1 → GPS module

    // ── Drivers ───────────────────────────────────────────────
    GpsDriver    _gpsDriver;

    // ── Services ──────────────────────────────────────────────
    TimeService  _timeSvc;      ///< RTC + GPS time sync (no hardware deps beyond RTC)
    GpsService   _gpsService;   ///< Duty-cycle FSM; depends on driver + timeSvc

    // ── Scheduler ─────────────────────────────────────────────
    Scheduler    _scheduler;

    State _state = State::BOOT;
};
