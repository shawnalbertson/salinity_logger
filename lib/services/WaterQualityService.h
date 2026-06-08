#pragma once
// ============================================================
//  WaterQualityService.h  –  RTD → EC measurement pipeline
//
//  Sampling strategy
//  ──────────────────
//  RTD and EC share CFG_SAMPLE_INTERVAL_MS (config.h).
//  Both are run on the same cooperative scheduler tick, so no
//  RTOS needed.
//
//  Each cycle: RTD reading is taken first for temperature
//  compensation, then EC is measured.  Snapshots are pushed to
//  CsvLogger; the sample timer in the scheduler writes the CSV row.
//
//  Pipeline timing (non-blocking):
//    RTD read:   ~600 ms
//    EC T comp:  ~300 ms
//    EC read:    ~600 ms
//    Total/EC cycle: ~1.5 s spread across normal ticks
//
//  Object graph:
//    WaterQualityService
//      ├─ RtdDriver(Wire, CFG_RTD_I2C_ADDR)
//      └─ EcDriver(Wire, CFG_EC_I2C_ADDR)
// ============================================================
#include "RtdDriver.h"
#include "EcDriver.h"
#include <stdint.h>

class CsvLogger;  // forward-declaration

class WaterQualityService {
public:
    WaterQualityService(TwoWire& wire,
                        uint8_t  rtdAddr,
                        uint8_t  ecAddr,
                        CsvLogger* csvLogger = nullptr);

    void begin();
    void update();

    float temperature()    const { return _rtd.temperature(); }
    float conductivity()   const { return _ec.conductivity_uScm(); }
    float salinity()       const { return _ec.salinity_psu(); }
    bool  hasTemperature() const { return _rtd.isValid(); }
    bool  hasSalinity()    const { return _ec.isValid(); }

private:
    enum class Phase : uint8_t { IDLE, RTD_READING, EC_READING };

    TwoWire&   _wire;
    RtdDriver  _rtd;
    EcDriver   _ec;
    CsvLogger* _csvLogger;

    Phase    _phase          = Phase::IDLE;
    bool     _ecCyclePending = false;
    uint32_t _rtdLastMs      = 0;
    uint32_t _ecLastMs       = 0;
};
