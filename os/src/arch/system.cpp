#include "system.h"


extern "C" void __libc_init_array(void);

// internal function pointer to user code entry point
static int (*g_user_main)(void) = nullptr;

extern "C" void os_register_user_main(int (*user_main_ptr)()) {
  g_user_main = user_main_ptr;
}

extern "C" {
    void _init(void) 
    {
        // leave empty or put early low-level hooks here if needed

        
    }

    void _fini(void) {
        // leave empty
    }
}


extern "C" void kernel_boot() {
  rtos::debug_printf("Initializing C++ Runtime (Global Constructors)...\n");

  __libc_init_array();

  rtos::debug_printf("Initializing Global Memory Pool...\n");
  g_global_ipc_pool.init(g_global_storage, GLOBAL_MEMPOOL_BLOCK_SIZE, GLOBAL_MEMPOOL_BLOCK_COUNT);

  rtos::debug_printf("OS Kernel Initialized Successfully!\n");

  int return_code = 0;

  if (g_user_main != nullptr) {
    return_code = g_user_main();
  } else {
    rtos::debug_printf("Error: No user application registered!\n");
    return_code = -1;
  }

  rtos::debug_printf("User application exited with code: %d\n", return_code);

  while (1) {
    __asm__ volatile("wfi");
  }
}