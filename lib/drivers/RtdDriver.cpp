// ============================================================
//  RtdDriver.cpp
// ============================================================
#include "RtdDriver.h"
#include "Logger.h"
#include <Arduino.h>
#include <stdlib.h>

static const char* TAG = "RTD_DRV";

RtdDriver::RtdDriver(TwoWire& wire, uint8_t addr)
    : _ezo(wire, addr) {}

void RtdDriver::begin() {
    if (!_ezo.ping()) {
        LOG_WARN(TAG, "EZO-RTD not found at I2C 0x%02X – temperature disabled", _ezo.address());
        return;
    }
    _found = true;

    // Query firmware info for the log (non-blocking; blocking read is fine at startup).
    char info[24] = {};
    _ezo.sendCommand("I");
    delay(300);
    _ezo.readResponse(info, sizeof(info));
    LOG_INFO(TAG, "EZO-RTD at 0x%02X  info: %s", _ezo.address(), info);
}

void RtdDriver::requestReading() {
    if (!_found || _state != State::IDLE) return;
    if (!_ezo.sendCommand("R")) {
        LOG_WARN(TAG, "I2C NACK sending R to EZO-RTD");
        return;
    }
    _cmdSentMs = millis();
    _state = State::READING;
}

bool RtdDriver::update() {
    if (_state != State::READING) return false;
    if (millis() - _cmdSentMs < RESPONSE_WAIT_MS) return false;

    char buf[16] = {};
    EzoStatus s = _ezo.readResponse(buf, sizeof(buf));

    if (s == EzoStatus::PROCESSING) return false;  // poll next tick

    _state = State::IDLE;

    if (s == EzoStatus::SUCCESS) {
        _tempC = atof(buf);
        _valid = true;
        LOG_DEBUG(TAG, "T = %.3f C", _tempC);
        return true;
    }

    LOG_WARN(TAG, "EZO-RTD read failed (status %d)", (int)s);
    return false;
}
