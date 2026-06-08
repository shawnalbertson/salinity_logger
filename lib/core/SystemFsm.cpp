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
                  CFG_SD_ENABLE ? &_csvLogger : nullptr),  // GPS updates position snapshot only
      _wqService(Wire, CFG_RTD_I2C_ADDR, CFG_EC_I2C_ADDR,
                 CFG_SD_ENABLE ? &_csvLogger : nullptr),
      _displayService(_displayDriver, _gpsService, _timeSvc,
                      CFG_WQ_ENABLE ? &_wqService : nullptr)
{}

// ── begin ────────────────────────────────────────────────────
void SystemFsm::begin() {
    // 1. Serial logger.
    Logger::begin(CFG_SERIAL_BAUD);
    LOG_INFO(TAG, "Swan Blues Ocean Sensing Platform – booting");

    // 2. TimeService.
    _timeSvc.begin();
    Logger::setTimeService(&_timeSvc);

    // 3. CsvLogger.
    if (CFG_SD_ENABLE) {
        if (!_csvLogger.begin(CFG_SD_CS_PIN)) {
            LOG_WARN(TAG, "SD card not available – CSV logging disabled");
        }
    }

    // 4. GpsService.
    _gpsService.begin();

    // 5. WaterQualityService (EZO-RTD + EZO-EC over I2C).
    if (CFG_WQ_ENABLE) {
        _wqService.begin();
    }

    // 6. DisplayService.
    _displayService.begin();

    // 7. Scheduler tasks.
    _scheduler.addTask("gps_svc",
                       CFG_TICK_MS,
                       [this]() { _gpsService.update(); });

    if (CFG_WQ_ENABLE) {
        _scheduler.addTask("wq_svc",
                           CFG_TICK_MS,
                           [this]() { _wqService.update(); });
    }

    _scheduler.addTask("display_svc",
                       CFG_TICK_MS,
                       [this]() { _displayService.update(); });

    if (CFG_SD_ENABLE) {
        _scheduler.addTask("csv_log",
                           CFG_SAMPLE_INTERVAL_MS,
                           [this]() { _csvLogger.logSample(); });
    }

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
