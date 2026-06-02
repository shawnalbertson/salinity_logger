#pragma once
// ============================================================
//  EcDriver.h  –  Atlas Scientific EZO-EC conductivity driver
//
//  Non-blocking state machine:
//    IDLE       → requestReading(tempC) sends "T,xx.xx" and
//                 starts a 300 ms temp-compensation timer
//    TEMP_COMP  → after 300 ms, drains the *OK response, sends
//                 "R", starts the 600 ms measurement timer
//    READING    → after 600 ms, reads and parses the EC response
//
//  update() returns true exactly once per completed sample.
//
//  Expected EZO-EC output format (configure with calibration
//  project: O,TDS,0 / O,SG,0 / O,EC,1 / O,SAL,1):
//    "EC_uScm,SAL_psu"  e.g. "52140.0,35.123"
//
//  The parser also handles the factory default 4-field output
//  "EC,TDS,SAL,SG" so the logger works even before calibration.
//
//  Wire.begin() must be called before begin().
// ============================================================
#include "EzoI2cDriver.h"
#include <stdint.h>

class EcDriver {
public:
    enum class State : uint8_t { IDLE, TEMP_COMP, READING };

    EcDriver(TwoWire& wire, uint8_t addr);

    void begin();

    /// Trigger a non-blocking EC measurement using tempC for
    /// temperature compensation.
    /// No-op if a measurement is already in flight or device not found.
    void requestReading(float tempC);

    /// Advance the state machine.  Returns true the one tick that a
    /// new sample becomes available.  Call every tick.
    bool update();

    float conductivity_uScm() const { return _conductivity; }
    float salinity_psu()      const { return _salinity; }
    bool  isValid()           const { return _valid; }
    bool  isFound()           const { return _found; }
    State state()             const { return _state; }

private:
    static constexpr uint32_t TEMP_COMP_WAIT_MS = 300;
    static constexpr uint32_t RESPONSE_WAIT_MS  = 600;

    static void _parseResponse(const char* buf, float& ec, float& sal);

    EzoI2cDriver _ezo;
    State        _state       = State::IDLE;
    uint32_t     _cmdSentMs   = 0;
    float        _conductivity = 0.0f;
    float        _salinity     = 0.0f;
    bool         _valid        = false;
    bool         _found        = false;
};
