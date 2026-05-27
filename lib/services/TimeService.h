#pragma once
// ============================================================
//  TimeService.h  –  Swan RTC management and GPS time sync
//
//  Time source hierarchy
//  ──────────────────────
//  The GPS FeatherWing MTK33x9 has a coin-cell-backed RTC that
//  survives power cycling.  The Swan has no VBAT, so its STM32
//  RTC resets to an invalid state on every cold boot.
//
//  Flow:
//    1. begin() checks the Swan RTC.  If year < 2024 → UNSYNCED.
//    2. GpsService calls syncFromGps() on the first good fix.
//       The Swan RTC is written and state moves to SYNCED.
//    3. needsSync() returns true while UNSYNCED, gating fix
//       acceptance in GpsService so we never log with a bad
//       timestamp.
//    4. After the initial sync, re-sync happens every
//       CFG_TIME_SYNC_INTERVAL_CYCLES GPS power cycles.
//    5. now() always reads from the Swan RTC (cheap, no UART).
//    6. isoTimestamp() formats the current RTC time as
//       ISO 8601 UTC: "2026-05-22T14:30:00Z"
// ============================================================
#include "GpsTypes.h"
#include <STM32RTC.h>
#include <stdint.h>

class TimeService {
public:
    enum class SyncState : uint8_t {
        UNSYNCED,   ///< Swan RTC has not yet been set from GPS
        SYNCED      ///< Swan RTC has been set at least once
    };

    TimeService();

    /// Initialise the RTC peripheral and determine sync state.
    /// Call before any other method.
    void begin();

    /// Called by GpsService each time a fix is accepted.
    /// Writes to the Swan RTC if a sync is due (initial boot or
    /// every CFG_TIME_SYNC_INTERVAL_CYCLES cycles thereafter).
    /// @param fix      Validated GPS fix with UTC datetime.
    /// @param cycleNum Current GPS power-cycle count (0-based).
    void onFixAccepted(const GpsFix& fix, uint32_t cycleNum);

    /// Returns true if the Swan RTC has not yet been synced.
    /// GpsService uses this to gate data logging.
    bool needsSync() const { return _state == SyncState::UNSYNCED; }

    /// Read the current Swan RTC time.
    GpsDateTime now() const;

    /// Format the current RTC time as ISO 8601 UTC.
    /// Writes into buf (caller supplies; needs ≥ 21 bytes).
    /// Returns buf for convenient use in log calls.
    /// Example: "2026-05-22T14:30:00Z"
    char* isoTimestamp(char* buf, size_t len) const;

    SyncState syncState() const { return _state; }

private:
    void _writeRtc(const GpsFix& fix);
    bool _rtcLooksValid() const;

    STM32RTC&  _rtc;
    SyncState  _state         = SyncState::UNSYNCED;
    uint32_t   _lastSyncCycle = 0;
};
