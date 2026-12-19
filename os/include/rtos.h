#pragma once

#include "rtos/memory.h"
#include "rtos/sync.h"
#include "rtos/tasks.h"
#include "rtos/util.h"

namespace rtos {
    void* alloc();
    void free(void* ptr);
}

int rtos_app_main();