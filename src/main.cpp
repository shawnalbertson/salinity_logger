// ============================================================
//  main.cpp  –  Swan Blues Ocean Sensing Platform
//
//  This file is intentionally minimal.  All application logic
//  lives in SystemFsm and the service/driver layers beneath it.
//  setup() and loop() are purely delegation shims.
// ============================================================
#include <Arduino.h>
#include "SystemFsm.h"

// Avoid collision with stdlib's ::system(const char*).
static SystemFsm gSystem;

void setup() {
    gSystem.begin();
}

void loop() {
    gSystem.update();
}
