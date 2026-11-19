#include "../os/kernel_api.h"
#include "../os/util/debug.h"

int init() {
    debug_printf("Hello from user code!\n");
    
    return 0;
}

APP_ENTRY(init)