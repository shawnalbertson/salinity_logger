#pragma once
// ============================================================
//  ISpi.h  –  Hardware Abstraction Layer: SPI interface
//
//  Drivers receive an ArduinoSpi& rather than a raw SPIClass so
//  that the concrete bus is named and injectable.  The interface
//  exists for symmetry with IUart and future mock-ability.
// ============================================================

class ISpi {
public:
    virtual ~ISpi() = default;
    virtual void begin() = 0;
};
