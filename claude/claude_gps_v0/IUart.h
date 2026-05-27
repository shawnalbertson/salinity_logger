#pragma once
// ============================================================
//  IUart.h  –  Hardware Abstraction Layer: UART interface
//
//  Drivers receive a pointer to IUart rather than a concrete
//  HardwareSerial so that they can be unit-tested against a
//  stub and ported to different MCU families without touching
//  driver code.
// ============================================================
#include <stdint.h>
#include <stddef.h>

class IUart {
public:
    virtual ~IUart() = default;

    virtual void    begin(uint32_t baud)        = 0;
    virtual int     available()                 = 0;
    virtual int     read()                      = 0;
    virtual size_t  write(uint8_t b)            = 0;
    virtual size_t  write(const uint8_t* buf,
                          size_t len)           = 0;
};
