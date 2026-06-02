// ============================================================
//  EzoI2cDriver.cpp
// ============================================================
#include "EzoI2cDriver.h"
#include <Wire.h>
#include <Arduino.h>
#include <string.h>

EzoI2cDriver::EzoI2cDriver(TwoWire& wire, uint8_t addr)
    : _wire(wire), _addr(addr) {}

bool EzoI2cDriver::ping() {
    _wire.beginTransmission(_addr);
    return _wire.endTransmission() == 0;
}

bool EzoI2cDriver::sendCommand(const char* cmd) {
    _wire.beginTransmission(_addr);
    _wire.write(reinterpret_cast<const uint8_t*>(cmd), strlen(cmd));
    return _wire.endTransmission() == 0;
}

EzoStatus EzoI2cDriver::readResponse(char* buf, size_t len) {
    if (len < 2) return EzoStatus::NO_DATA;

    uint8_t requested = (uint8_t)(len - 1);  // reserve room for null terminator
    uint8_t received  = _wire.requestFrom(_addr, requested);
    if (received == 0) return EzoStatus::NO_DATA;

    uint8_t code = (uint8_t)_wire.read();
    EzoStatus status = static_cast<EzoStatus>(code);

    if (status == EzoStatus::SUCCESS) {
        size_t i = 0;
        while (_wire.available() && i < len - 1) {
            char c = (char)_wire.read();
            if (c == '\0') break;
            buf[i++] = c;
        }
        buf[i] = '\0';
    }

    while (_wire.available()) _wire.read();  // drain bus
    return status;
}

void EzoI2cDriver::sleep() {
    sendCommand("Sleep");
}

void EzoI2cDriver::wakeup() {
    _wire.beginTransmission(_addr);
    _wire.endTransmission();
    delay(1);
}
