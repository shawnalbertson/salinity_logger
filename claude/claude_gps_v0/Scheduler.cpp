// ============================================================
//  Scheduler.cpp
// ============================================================
#include "Scheduler.h"
#include "Logger.h"
#include <Arduino.h>

static const char* TAG = "SCHED";

bool Scheduler::addTask(const char* name,
                        uint32_t    intervalMs,
                        std::function<void()> callback) {
    if (_count >= SCHEDULER_MAX_TASKS) {
        LOG_ERROR(TAG, "Task table full – cannot add '%s'", name);
        return false;
    }
    _tasks[_count] = { name, intervalMs, millis(), callback };
    LOG_DEBUG(TAG, "Registered task '%s' every %lu ms", name, (unsigned long)intervalMs);
    _count++;
    return true;
}

void Scheduler::tick() {
    const uint32_t now = millis();
    for (uint8_t i = 0; i < _count; ++i) {
        SchedulerTask& t = _tasks[i];
        if (now - t.lastRunMs >= t.intervalMs) {
            t.lastRunMs = now;
            t.callback();
        }
    }
}
