#pragma once
// ============================================================
//  GpsService.h  –  Application-level GPS service
//
//  Responsibilities
//  ─────────────────
//  • Own a reference to the GpsDriver.
//  • Enforce the configured sample interval (CFG_GPS_SAMPLE_INTERVAL_MS).
//  • Gate fixes on HDOP quality (CFG_GPS_MAX_HDOP).
//  • Expose the last *accepted* fix to the rest of the app.
//  • Emit structured log lines when a new accepted fix is ready.
//
//  This layer deliberately contains zero hardware references.
//  It only knows about GpsDriver (the abstracted driver), the
//  logger, and the config constants.
// ============================================================
#include "GpsDriver.h"
#include "GpsTypes.h"
#include <stdint.h>

class GpsService {
public:
    explicit GpsService(GpsDriver& driver);

    /// Call once from setup() after the driver has been started.
    void begin();

    /// Call every tick from the scheduler.
    void update();

    /// Returns the last fix that passed the quality gate.
    GpsFix lastAcceptedFix() const { return _lastAccepted; }

    /// True if at least one accepted fix has been recorded.
    bool hasValidFix() const { return _lastAccepted.valid; }

private:
    void _logFix(const GpsFix& fix);

    GpsDriver& _driver;
    GpsFix     _lastAccepted;
    uint32_t   _lastSampleMs = 0;
};
