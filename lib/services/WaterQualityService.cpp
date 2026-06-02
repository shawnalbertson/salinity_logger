// ============================================================
//  WaterQualityService.cpp
// ============================================================
#include "WaterQualityService.h"
#include "CsvLogger.h"
#include "Logger.h"
#include "config.h"
#include <Wire.h>
#include <Arduino.h>

static const char* TAG = "WQ_SVC";

WaterQualityService::WaterQualityService(TwoWire& wire,
                                         uint8_t  rtdAddr,
                                         uint8_t  ecAddr,
                                         CsvLogger* csvLogger)
    : _wire(wire),
      _rtd(wire, rtdAddr),
      _ec(wire, ecAddr),
      _csvLogger(csvLogger)
{}

void WaterQualityService::begin() {
    _wire.begin();
    _rtd.begin();
    _ec.begin();

    // Set both intervals in the past so the first update() fires immediately.
    // uint32_t subtraction wraps intentionally (standard Arduino timing pattern).
    _rtdLastMs = millis() - CFG_RTD_SAMPLE_INTERVAL_MS;
    _ecLastMs  = millis() - CFG_EC_SAMPLE_INTERVAL_MS;

    LOG_INFO(TAG, "Water quality service ready  RTD=%s  EC=%s  "
             "RTD_interval=%lu s  EC_interval=%lu s",
             _rtd.isFound() ? "OK" : "NOT FOUND",
             _ec.isFound()  ? "OK" : "NOT FOUND",
             (unsigned long)(CFG_RTD_SAMPLE_INTERVAL_MS / 1000),
             (unsigned long)(CFG_EC_SAMPLE_INTERVAL_MS  / 1000));
}

void WaterQualityService::update() {
    const uint32_t now = millis();

    // ── Idle: decide what to start next ──────────────────────
    if (_phase == Phase::IDLE) {
        bool rtdDue = (now - _rtdLastMs >= CFG_RTD_SAMPLE_INTERVAL_MS);
        bool ecDue  = (now - _ecLastMs  >= CFG_EC_SAMPLE_INTERVAL_MS);

        if (rtdDue || ecDue) {
            if (!_rtd.isFound()) {
                // No RTD; EC can't get temperature compensation.
                // If EC is present, sample anyway using last known temp.
                if (ecDue && _ec.isFound() && _ec.isValid()) {
                    _ec.requestReading(_rtd.temperature());  // stale or 0
                    _phase = Phase::EC_READING;
                    _ecCyclePending = false;
                }
                _rtdLastMs = now;
                _ecLastMs  = now;
                return;
            }
            _ecCyclePending = ecDue;
            _rtd.requestReading();
            _phase = Phase::RTD_READING;
        }
        return;
    }

    // ── RTD in-flight ─────────────────────────────────────────
    if (_phase == Phase::RTD_READING) {
        if (!_rtd.update()) return;

        _rtdLastMs = now;
        if (_csvLogger) _csvLogger->updateTemperature(_rtd.temperature());

        if (_ecCyclePending && _ec.isFound()) {
            _ec.requestReading(_rtd.temperature());
            _phase = Phase::EC_READING;
            _ecCyclePending = false;
        } else {
            _phase = Phase::IDLE;
        }
        return;
    }

    // ── EC in-flight ──────────────────────────────────────────
    if (_phase == Phase::EC_READING) {
        if (!_ec.update()) return;

        _ecLastMs = now;
        if (_csvLogger) {
            _csvLogger->updateConductivity(_ec.conductivity_uScm(), _ec.salinity_psu());
        }
        _phase = Phase::IDLE;
        LOG_INFO(TAG, "Sample: T=%.3f C  EC=%.1f uS/cm  SAL=%.3f PSU",
                 _rtd.temperature(), _ec.conductivity_uScm(), _ec.salinity_psu());
    }
}
