#pragma once
// ============================================================
//  WaterQualityService.h  –  RTD → EC measurement pipeline
//
//  Sampling strategy
//  ──────────────────
//  RTD and EC each have their own interval (config.h).
//  Both are run on the same cooperative scheduler tick, so no
//  RTOS needed.
//
//  When an EC sample is due, the service first takes a fresh
//  RTD reading and uses that temperature for EC compensation
//  before triggering the EC measurement.  This guarantees the
//  conductivity reading always has the most accurate in-situ
//  temperature available.
//
//  When only the RTD interval fires (between EC cycles), a
//  temperature-only reading is taken and the snapshot is
//  updated for display purposes.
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
