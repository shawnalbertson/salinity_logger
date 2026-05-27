// ============================================================
//  main.cpp  –  Swan Blues Ocean Sensing Platform
//
//  This file is intentionally minimal.  All application logic
//  lives in SystemFsm and the service/driver layers beneath it.
//  setup() and loop() are purely delegation shims.
// ============================================================
#include <Arduino.h>
#include "SystemFsm.h"

static SystemFsm system;

void setup() {
    system.begin();
}

void loop() {
    system.update();
}
