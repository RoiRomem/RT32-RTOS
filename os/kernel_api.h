// this file is deprecated and will be removed in a future commit. please use rtos.h

#pragma once

#include "arch/system.h"

// this handles the ugly extern "C" annotaion so that we can just use APP_ENTRY() in user code
extern "C" {
    void os_register_user_main(int (*user_main_ptr)());
}

// a clean macro for the user to define his app entry point, which will be called from the kernel
#define APP_ENTRY(func) \
    static int _app_init_dummy = []() { \
        os_register_user_main(func); \
        return 0; \
    }();

