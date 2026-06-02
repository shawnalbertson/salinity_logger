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
//    ArduinoSpi
//       └─ DisplayDriver
//    TimeService
//    CsvLogger(TimeService)
//    GpsService(GpsDriver, TimeService, enPin, CsvLogger*)
//    WaterQualityService(Wire, rtdAddr, ecAddr, CsvLogger*)
//    DisplayService(DisplayDriver, GpsService, TimeService, WaterQualityService*)
//    Scheduler
// ============================================================
#include "Scheduler.h"
#include "GpsDriver.h"
#include "GpsService.h"
#include "CsvLogger.h"
#include "TimeService.h"
#include "DisplayDriver.h"
#include "DisplayService.h"
#include "WaterQualityService.h"
#include "ArduinoUart.h"
#include "ArduinoSpi.h"
#include "config.h"
#include <Wire.h>

class SystemFsm {
public:
    enum class State : uint8_t { BOOT, RUNNING, SLEEP, FAULT };

    SystemFsm();

    void begin();
    void update();

    State state() const { return _state; }

private:
    void _enterRunning();
    void _enterFault(const char* reason);

    // ── HAL ───────────────────────────────────────────────────
    ArduinoUart  _gpsUart;
    ArduinoSpi   _displaySpi;

    // ── Drivers ───────────────────────────────────────────────
    GpsDriver     _gpsDriver;
    DisplayDriver _displayDriver;

    // ── Services ──────────────────────────────────────────────
    TimeService          _timeSvc;
    CsvLogger            _csvLogger;
    GpsService           _gpsService;
    WaterQualityService  _wqService;
    DisplayService       _displayService;

    // ── Scheduler ─────────────────────────────────────────────
    Scheduler    _scheduler;

    State _state = State::BOOT;
};
