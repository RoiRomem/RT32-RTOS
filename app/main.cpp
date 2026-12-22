#include "../os/include/rtos.h"
#include <cstdint>

#define TEST_LIFECYCLE 0

int rtos_app_main() {
    rtos::debug_printf("Hello from the RTOS application!\n");
    return 0;
}