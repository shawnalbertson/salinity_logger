// ============================================================
//  SystemFsm.cpp
// ============================================================
#include "SystemFsm.h"
#include "Logger.h"
#include <Arduino.h>

static const char* TAG = "SYS_FSM";

// ── Constructor ──────────────────────────────────────────────
SystemFsm::SystemFsm()
    : _gpsUart(Serial1),
      _displaySpi(SPI),
      _gpsDriver(_gpsUart, CFG_GPS_UPDATE_HZ),
      _displayDriver(_displaySpi,
                     CFG_DISPLAY_CS_PIN, CFG_DISPLAY_DC_PIN,
                     CFG_DISPLAY_RST_PIN, CFG_DISPLAY_SRAM_CS,
                     CFG_DISPLAY_BUSY_PIN),
      _timeSvc(),
      _csvLogger(_timeSvc),
      _gpsService(_gpsDriver, _timeSvc, CFG_GPS_EN_PIN,
                  CFG_SD_ENABLE ? &_csvLogger : nullptr),
      _displayService(_displayDriver, _gpsService, _timeSvc)
{}

// ── begin ────────────────────────────────────────────────────
void SystemFsm::begin() {
    // 1. Serial logger first – uptime-counter timestamps until RTC syncs.
    Logger::begin(CFG_SERIAL_BAUD);
    LOG_INFO(TAG, "Swan Blues Ocean Sensing Platform – booting");

    // 2. TimeService: reads Swan RTC; logs restored time or warns UNSYNCED.
    //    Register with Logger immediately so that once needsSync() clears
    //    (after the first GPS sync) all subsequent log lines automatically
    //    switch to ISO 8601 UTC without any further intervention.
    _timeSvc.begin();
    Logger::setTimeService(&_timeSvc);

    // 3. CsvLogger: initialise SD card.  Failure is non-fatal; GpsService
    //    holds a nullptr when CFG_SD_ENABLE is false so logFix() is a no-op.
    if (CFG_SD_ENABLE) {
        if (!_csvLogger.begin(CFG_SD_CS_PIN)) {
            LOG_WARN(TAG, "SD card not available – CSV logging disabled");
        }
    }

    // 4. GpsService: configures EN pin, arms duty-cycle timer.
    _gpsService.begin();

    // 5. DisplayService: initialises SSD1680 and shows first frame.
    _displayService.begin();

    // 6. Scheduler tasks.
    _scheduler.addTask("gps_svc",
                       CFG_TICK_MS,
                       [this]() { _gpsService.update(); });

    _scheduler.addTask("display_svc",
                       CFG_TICK_MS,
                       [this]() { _displayService.update(); });

    _enterRunning();
}

// ── update ───────────────────────────────────────────────────
void SystemFsm::update() {
    switch (_state) {
        case State::BOOT:    break;
        case State::RUNNING: _scheduler.tick(); break;
        case State::SLEEP:   break;
        case State::FAULT:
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
