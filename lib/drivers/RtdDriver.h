#pragma once
// ============================================================
//  RtdDriver.h  –  Atlas Scientific EZO-RTD temperature driver
//
//  Non-blocking state machine:
//    IDLE      → requestReading() sends "R", starts 600 ms timer
//    READING   → update() polls until timer elapses, then reads
//
//  Call requestReading() to start a measurement, then call
//  update() on every scheduler tick.  update() returns true
//  exactly once when a new temperature value is available.
//
//  Wire.begin() must be called before begin().
// ============================================================
#include "EzoI2cDriver.h"
#include <stdint.h>

class RtdDriver {
public:
    enum class State : uint8_t { IDLE, READING };

    RtdDriver(TwoWire& wire, uint8_t addr);

    void begin();

    /// Trigger a non-blocking temperature measurement.
    /// No-op if a measurement is already in flight or device not found.
    void requestReading();

    /// Advance the state machine.  Returns true the one tick that a
    /// new temperature value becomes available.  Call every tick.
    bool update();

    float temperature() const { return _tempC; }
    bool  isValid()     const { return _valid; }
    bool  isFound()     const { return _found; }
    State state()       const { return _state; }

private:
    static constexpr uint32_t RESPONSE_WAIT_MS = 600;

    EzoI2cDriver _ezo;
    State        _state     = State::IDLE;
    uint32_t     _cmdSentMs = 0;
    float        _tempC     = 0.0f;
    bool         _valid     = false;
    bool         _found     = false;
};
