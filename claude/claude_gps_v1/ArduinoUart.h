#pragma once
// ============================================================
//  ArduinoUart.h  –  IUart concrete implementation wrapping
//                    Arduino's HardwareSerial.
//
//  Instantiate one of these and pass it to drivers that accept
//  an IUart&.  On the Swan the GPS is wired to Serial1.
// ============================================================
#include "IUart.h"
#include <Arduino.h>

class ArduinoUart : public IUart {
public:
    explicit ArduinoUart(HardwareSerial& serial) : _serial(serial) {}

    void   begin(uint32_t baud)                      override { _serial.begin(baud); }
    int    available()                               override { return _serial.available(); }
    int    read()                                    override { return _serial.read(); }
    size_t write(uint8_t b)                          override { return _serial.write(b); }
    size_t write(const uint8_t* buf, size_t len)     override { return _serial.write(buf, len); }

    /// Expose the underlying stream so Adafruit_GPS (which requires a
    /// HardwareSerial* in its constructor) can be initialised correctly.
    HardwareSerial& serial() { return _serial; }

private:
    HardwareSerial& _serial;
};
