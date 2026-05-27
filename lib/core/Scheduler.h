#pragma once
// ============================================================
//  Scheduler.h  –  Lightweight cooperative task scheduler
//
//  Instead of a giant loop() with if-millis() blocks scattered
//  everywhere, tasks register themselves here and the scheduler
//  calls them at their requested period.
//
//  This is intentionally simple: single-threaded, no preemption,
//  no dynamic allocation.  Tasks must be non-blocking.
// ============================================================
#include <stdint.h>
#include <stddef.h>
#include <functional>

/// Maximum number of tasks that can be registered.
static constexpr uint8_t SCHEDULER_MAX_TASKS = 8;

struct SchedulerTask {
    const char*           name        = nullptr;
    uint32_t              intervalMs  = 0;
    uint32_t              lastRunMs   = 0;
    std::function<void()> callback;
};

class Scheduler {
public:
    /// Register a periodic task.
    /// @param name        Debug label (stored by pointer – use a string literal).
    /// @param intervalMs  How often to call callback.
    /// @param callback    Non-blocking function to execute.
    /// @returns true on success, false if the task table is full.
    bool addTask(const char* name,
                 uint32_t    intervalMs,
                 std::function<void()> callback);

    /// Call from loop() as fast as possible.
    void tick();

private:
    SchedulerTask _tasks[SCHEDULER_MAX_TASKS];
    uint8_t       _count = 0;
};
