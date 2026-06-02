// ============================================================
//  EcDriver.cpp
// ============================================================
#include "EcDriver.h"
#include "Logger.h"
#include <Arduino.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static const char* TAG = "EC_DRV";

EcDriver::EcDriver(TwoWire& wire, uint8_t addr)
    : _ezo(wire, addr) {}

void EcDriver::begin() {
    if (!_ezo.ping()) {
        LOG_WARN(TAG, "EZO-EC not found at I2C 0x%02X – conductivity disabled", _ezo.address());
        return;
    }
    _found = true;

    char info[24] = {};
    _ezo.sendCommand("I");
    delay(300);
    _ezo.readResponse(info, sizeof(info));

    char cal[16] = {};
    _ezo.sendCommand("CAL,?");
    delay(300);
    _ezo.readResponse(cal, sizeof(cal));

    // Enforce the output format the parser expects: EC and SAL only.
    // The EZO stores this in EEPROM so it persists; we set it on every
    // boot as a defensive measure against stale field configuration.
    _ezo.sendCommand("O,TDS,0"); delay(300);
    char discard[8] = {};
    _ezo.readResponse(discard, sizeof(discard));
    _ezo.sendCommand("O,SG,0");  delay(300);
    _ezo.readResponse(discard, sizeof(discard));
    _ezo.sendCommand("O,EC,1");  delay(300);
    _ezo.readResponse(discard, sizeof(discard));
    _ezo.sendCommand("O,S,1"); delay(300);   // EZO-EC token is "S", not "SAL"
    _ezo.readResponse(discard, sizeof(discard));

    char outputs[24] = {};
    _ezo.sendCommand("O,?");
    delay(300);
    _ezo.readResponse(outputs, sizeof(outputs));

    LOG_INFO(TAG, "EZO-EC at 0x%02X  info:%s  cal:%s  out:%s",
             _ezo.address(), info, cal, outputs);
}

void EcDriver::requestReading(float tempC) {
    if (!_found || _state != State::IDLE) return;

    char cmd[16];
    snprintf(cmd, sizeof(cmd), "T,%.2f", (double)tempC);
    if (!_ezo.sendCommand(cmd)) {
        LOG_WARN(TAG, "I2C NACK sending T cmd to EZO-EC");
        return;
    }
    _cmdSentMs = millis();
    _state = State::TEMP_COMP;
}

bool EcDriver::update() {
    if (_state == State::IDLE) return false;

    const uint32_t elapsed = millis() - _cmdSentMs;

    if (_state == State::TEMP_COMP) {
        if (elapsed < TEMP_COMP_WAIT_MS) return false;

        char discard[8] = {};
        EzoStatus s = _ezo.readResponse(discard, sizeof(discard));
        if (s == EzoStatus::PROCESSING) return false;

        if (!_ezo.sendCommand("R")) {
            LOG_WARN(TAG, "I2C NACK sending R to EZO-EC");
            _state = State::IDLE;
            return false;
        }
        _cmdSentMs = millis();
        _state = State::READING;
        return false;
    }

    // State::READING
    if (elapsed < RESPONSE_WAIT_MS) return false;

    char buf[48] = {};
    EzoStatus s = _ezo.readResponse(buf, sizeof(buf));

    if (s == EzoStatus::PROCESSING) return false;

    _state = State::IDLE;

    if (s == EzoStatus::SUCCESS) {
        LOG_DEBUG(TAG, "raw: '%s' (%d fields)", buf,
                  [](const char* s){ int n=0; for(;*s;s++) if(*s==',') n++; return n+1; }(buf));
        _parseResponse(buf, _conductivity, _salinity);
        _valid = true;
        LOG_DEBUG(TAG, "EC = %.2f uS/cm  SAL = %.3f PSU", _conductivity, _salinity);
        return true;
    }

    LOG_WARN(TAG, "EZO-EC read failed (status %d)", (int)s);
    return false;
}

// Handles two layouts depending on how outputs are configured:
//   4-field default:  EC, TDS, SAL, SG   → EC=field[0], SAL=field[2]
//   2-field (post-cal config): EC, SAL   → EC=field[0], SAL=field[1]
void EcDriver::_parseResponse(const char* buf, float& ec, float& sal) {
    char tmp[48];
    strncpy(tmp, buf, sizeof(tmp) - 1);
    tmp[sizeof(tmp) - 1] = '\0';

    const char* fields[4] = {nullptr, nullptr, nullptr, nullptr};
    int n = 0;
    char* tok = strtok(tmp, ",");
    while (tok && n < 4) {
        fields[n++] = tok;
        tok = strtok(nullptr, ",");
    }

    ec  = (n >= 1) ? atof(fields[0]) : 0.0f;
    // 4 fields: EC,TDS,SAL,SG – SAL is index 2
    // 2 fields: EC,SAL         – SAL is index 1
    // 3 fields: ambiguous; treat SAL as index 2 (TDS still present)
    sal = (n >= 4) ? atof(fields[2]) :
          (n >= 2) ? atof(fields[1]) : 0.0f;
}
