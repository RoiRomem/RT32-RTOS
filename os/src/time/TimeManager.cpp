#pragma once
#include "../../include/rtos/time.h"

extern "C" void rtos_check_timers() {
    ++rtos::unsafe::gTickCount;
    rtos::timer_manager.checkTimers(rtos::unsafe::gTickCount);
}