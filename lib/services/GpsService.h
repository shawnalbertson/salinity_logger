#pragma once
// ============================================================
//  GpsService.h  –  GPS duty-cycle state machine
//
//  States
//  ──────
//  SLEEPING      Module off; waiting for sleep interval to expire.
//  POWERING_UP   EN asserted; waiting for UART to stabilise.
//  ACQUIRING     Parsing NMEA; waiting for acceptable fix.
//  FIX_ACCEPTED  Good fix logged; powering down this tick.
//
//  Time sync gating
//  ─────────────────
//  On the very first boot the Swan RTC is invalid.  Any GPS
//  cycle that completes with a valid fix will call
//  TimeService::onFixAccepted() first.  If TimeService still
//  reports needsSync() after that call (GPS date not yet
//  decoded), the fix is NOT logged – we power down and try
//  again next cycle.  This prevents data records with
//  timestamps of 2000-01-01.
//
//  The power-cycle counter (_cycleCount) is passed to
//  TimeService so it can decide whether a periodic re-sync
//  is due per CFG_TIME_SYNC_INTERVAL_CYCLES.
// ============================================================
#include "GpsDriver.h"
#include "GpsTypes.h"
#include "TimeService.h"
#include <stdint.h>

class CsvLogger;  // forward declaration – avoid pulling in SD.h here

class GpsService {
public:
    enum class State : uint8_t {
        SLEEPING,
        POWERING_UP,
        ACQUIRING,
        FIX_ACCEPTED
    };

    /// @param csvLogger  Optional CSV logger; pass nullptr to disable SD logging.
    GpsService(GpsDriver& driver, TimeService& timeSvc, int16_t enPin,
               CsvLogger* csvLogger = nullptr);

    void begin();
    void update();

    GpsFix lastAcceptedFix() const { return _lastAccepted; }
    bool   hasValidFix()     const { return _lastAccepted.valid; }
    State  state()           const { return _state; }

    /// Total number of GPS power-on cycles since boot.
    uint32_t cycleCount() const { return _cycleCount; }

    static const char* stateName(State s);

private:
    void _powerOn();
    void _powerOff();
    void _handleFix(const GpsFix& fix);
    void _enterState(State s);

    GpsDriver&   _driver;
    TimeService& _timeSvc;
    CsvLogger*   _csvLogger;
    int16_t      _enPin;

    GpsFix   _lastAccepted;
    State    _state        = State::SLEEPING;
    uint32_t _stateEntryMs = 0;
    uint32_t _cycleCount   = 0;   ///< increments each POWERING_UP entry
};
