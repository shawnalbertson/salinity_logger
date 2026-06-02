#pragma once
// ============================================================
//  EzoI2cDriver.h  –  Low-level I2C transport for Atlas
//                     Scientific EZO circuit boards
//
//  All EZO circuits share the same ASCII command/response
//  protocol over I2C:
//    1. Write the command string to the device address.
//    2. Wait the command-specific processing time.
//    3. Read N bytes; the first byte is a status code.
//
//  Status codes
//  ─────────────
//  1   SUCCESS      Response bytes follow.
//  2   SYNTAX_ERR   Unrecognised command.
//  254 PROCESSING   Device not done yet; poll again.
//  255 NO_DATA      Nothing to read.
//
//  This class handles only the raw transport.  RTD- and
//  EC-specific command sets live in their own driver classes.
// ============================================================

#include <stdint.h>
#include <stddef.h>

class TwoWire;  // forward-declaration; callers must #include <Wire.h>

enum class EzoStatus : uint8_t {
    SUCCESS    = 1,
    SYNTAX_ERR = 2,
    PROCESSING = 254,
    NO_DATA    = 255
};

class EzoI2cDriver {
public:
    EzoI2cDriver(TwoWire& wire, uint8_t addr);

    /// Returns true if the device ACKs on the I2C bus.
    bool ping();

    /// Transmit an ASCII command.  Returns false on NACK.
    bool sendCommand(const char* cmd);

    /// Read up to (len-1) bytes into buf (null-terminated).
    /// Returns the EZO status byte; buf is only valid on SUCCESS.
    EzoStatus readResponse(char* buf, size_t len);

    /// Put the EZO into low-power sleep mode.
    void sleep();

    /// Wake a sleeping EZO (any I2C write wakes it; ~1 ms delay).
    void wakeup();

    uint8_t address() const { return _addr; }

private:
    TwoWire& _wire;
    uint8_t  _addr;
};
