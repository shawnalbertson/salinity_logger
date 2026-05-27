// ============================================================
//  SystemFsm.cpp
// ============================================================
#include "SystemFsm.h"
#include "Logger.h"
#include <Arduino.h>

static const char* TAG = "SYS_FSM";

// ── Constructor ──────────────────────────────────────────────
// Build the object graph by injecting dependencies downward:
//   ArduinoUart → GpsDriver → GpsService
// Nothing runs until begin() is called.
SystemFsm::SystemFsm()
    : _gpsUart(Serial1),
      _gpsDriver(_gpsUart, CFG_GPS_UPDATE_HZ),
      _gpsService(_gpsDriver)
{}

// ── begin ────────────────────────────────────────────────────
void SystemFsm::begin() {
    // 1. Logger first (so every subsequent step can log).
    Logger::begin(CFG_SERIAL_BAUD);
    LOG_INFO(TAG, "Swan Blues Ocean Sensing Platform – booting");

    // 2. Start GPS driver.
    _gpsDriver.begin(CFG_GPS_BAUD);

    // 3. Notify service layer that hardware is ready.
    _gpsService.begin();

    // 4. Register periodic tasks with the scheduler.
    //    GpsService::update() handles its own sample-interval
    //    gate internally; we tick it faster so the NMEA parser
    //    stays fed regardless of the application sample rate.
    _scheduler.addTask("gps_update",
                       CFG_TICK_MS,
                       [this]() { _gpsService.update(); });

    _enterRunning();
}

// ── update ───────────────────────────────────────────────────
void SystemFsm::update() {
    switch (_state) {
        case State::BOOT:
            // Should not reach here; begin() transitions to RUNNING.
            break;

        case State::RUNNING:
            _scheduler.tick();
            break;

        case State::SLEEP:
            // Future: deep-sleep entry / wake logic here.
            break;

        case State::FAULT:
            // Blink the LED slowly to signal a fault.
            // A watchdog would reset the system after a timeout.
            delay(1000);
            digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
            break;
    }
}

// ── Private ──────────────────────────────────────────────────
void SystemFsm::_enterRunning() {
    _state = State::RUNNING;
    LOG_INFO(TAG, "System state → RUNNING");
}

void SystemFsm::_enterFault(const char* reason) {
    _state = State::FAULT;
    LOG_ERROR(TAG, "System state → FAULT: %s", reason);
    pinMode(LED_BUILTIN, OUTPUT);
}
