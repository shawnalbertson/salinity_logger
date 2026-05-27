#pragma once
// ============================================================
//  ArduinoSpi.h  –  ISpi concrete implementation wrapping
//                   Arduino's SPIClass.
//
//  Instantiate one of these and pass it to drivers that accept
//  an ArduinoSpi&.  bus() exposes the underlying SPIClass so
//  Adafruit libraries (which require SPIClass*) can be wired up.
// ============================================================
#include "ISpi.h"
#include <SPI.h>

class ArduinoSpi : public ISpi {
public:
    explicit ArduinoSpi(SPIClass& spi = SPI) : _spi(spi) {}

    void      begin() override { _spi.begin(); }
    SPIClass& bus()            { return _spi; }

private:
    SPIClass& _spi;
};
