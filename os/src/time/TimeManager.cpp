#pragma once
#include "../../include/rtos/time.h"

namespace rtos {
    rtos::TimerManager<RTOS_MAX_TIMER> timer_manager;
    namespace unsafe {
        static volatile uint32_t gTickCount = 0;
    }
}

extern "C" void rtos_check_timers() {
    ++rtos::unsafe::gTickCount;
    rtos::timer_manager.checkTimers(rtos::unsafe::gTickCount);
}

extern "C" void rtos_wake_tasks() {
    // does nothing for now
}