#include "../os/kernel_api.h"
#include "../os/util/debug.h"

int init() 
{
    debug_printf("Hello from user code!\n");
    debug_printf("This is a test of the RTOS kernel and memory pool system.\n");
    void* ptr = galloc();
    if (ptr != nullptr) {
        debug_printf("Successfully allocated memory from the global memory pool at address: %p\n", ptr);
    } else {
        debug_printf("Failed to allocate memory from the global memory pool.\n");
        return -1;
    }

    debug_printf("putting 12 into the allocated memory block...\n");
    *static_cast<int*>(ptr) = 12;
    debug_printf("Value at allocated memory block: %d\n", *static_cast<int*>(ptr));

    gfree(ptr);
    debug_printf("Successfully freed memory back to the global memory pool.\n");
    

    return 0;
}

APP_ENTRY(init)