#pragma once
// ============================================================
//  GpsDriver.h  –  Low-level driver for the Adafruit Ultimate
//                  GPS FeatherWing (MTK3339).
//
//  Responsibilities
//  ─────────────────
//  • Open the UART at the configured baud rate.
//  • Feed incoming bytes into the Adafruit GPS parser each tick.
//  • Expose the latest fix via lastFix().
//  • Manage the internal state machine (INIT → ACQUIRING → FIX
//    → LOST) so callers don't need to.
//
//  This driver does NOT decide when to sample or log – that is
//  the job of GpsService.
// ============================================================
#include "GpsTypes.h"
#include "IUart.h"
#include <Adafruit_GPS.h>

class GpsDriver {
public:
    enum class State : uint8_t {
        INIT,       ///< Not yet started
        ACQUIRING,  ///< Searching for satellites
        FIX,        ///< Valid fix available
        LOST        ///< Fix was held but is now stale
    };

    /// @param uart   HAL UART connected to the GPS module.
    /// @param updateHz  NMEA output rate (1, 5, or 10 Hz).
    GpsDriver(IUart& uart, uint8_t updateHz = 1);

    /// Call once from setup().
    void begin(uint32_t baud);

    /// Call every tick (≤ CFG_TICK_MS ms interval) from the main loop.
    /// Feeds the NMEA parser and advances the internal state machine.
    void update();

    /// Returns a copy of the most recent fix struct.
    GpsFix lastFix() const { return _fix; }

    /// Current state of the driver state machine.
    State state() const { return _state; }

    /// Human-readable state name for logging.
    static const char* stateName(State s);

private:
    void _applyFix();   ///< Copy Adafruit_GPS fields into _fix
    void _configure();  ///< Send MTK init sentences

    IUart&      _uart;
    uint8_t     _updateHz;
    Adafruit_GPS _gps;  ///< Adafruit parser instance
    GpsFix      _fix;
    State       _state = State::INIT;
};
