#pragma once
// ============================================================
//  SystemFsm.h  –  Top-level application finite state machine
//
//  States
//  ──────
//  BOOT      Power-on; hardware initialisation in progress.
//  RUNNING   Normal operation; scheduler and services active.
//  SLEEP     Low-power mode (not yet implemented – placeholder).
//  FAULT     Unrecoverable error; log and halt.
//
//  The FSM owns the scheduler and all services, keeping main.cpp
//  free of object construction details.
// ============================================================
#include "Scheduler.h"
#include "GpsService.h"
#include "GpsDriver.h"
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

    // ── Hardware / HAL objects ────────────────────────────────
    ArduinoUart _gpsUart;   ///< Wraps Serial1 (GPS TX→RX1, GPS RX←TX1)

    // ── Driver objects ────────────────────────────────────────
    GpsDriver   _gpsDriver;

    // ── Service objects ───────────────────────────────────────
    GpsService  _gpsService;

    // ── Scheduler ─────────────────────────────────────────────
    Scheduler   _scheduler;

    State _state = State::BOOT;
};
