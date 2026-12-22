#include "system.h"
#include "../../include/rtos.h"
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

extern "C" void __libc_init_array(void);
// extern "C" void* __dso_handle __attribute__((weak)) = nullptr;

// make sure rtos.h (or tasks.h) exposes: extern rtos::TaskManager task_manager;
extern rtos::TaskManager task_manager;

extern "C" {
void _init() {}
void _fini() {}

__attribute__((weak)) void __cxa_pure_virtual() {
  __asm__ volatile("cpsid i");
  while (1) {
  }
}
}

extern "C" {

__attribute__((weak)) int _close(int) {
  errno = ENOSYS;
  return -1;
}

__attribute__((weak)) int _lseek(int, int, int) {
  errno = ENOSYS;
  return -1;
}

__attribute__((weak)) int _read(int, char *, int) {
  errno = ENOSYS;
  return -1;
}

__attribute__((weak)) int _write(int, const char *, int) {
  errno = ENOSYS;
  return -1;
}
}

extern "C" void kernel_boot() {
  // run global constructors before anything (including debug_printf) touches C++ objects
  __libc_init_array();

  rtos::debug_printf("C++ Runtime (Global Constructors) initialized.\n");

  rtos::debug_printf("Initializing Global Memory Pool...\n");
  g_global_ipc_pool.init(g_global_storage, GLOBAL_MEMPOOL_BLOCK_SIZE,
                         GLOBAL_MEMPOOL_BLOCK_COUNT);

  // init scheduler state and register idleTask_ before user registers tasks
  task_manager.init();

  rtos::debug_printf("OS Kernel Initialized Successfully!\n");

  int return_code = rtos_app_main();

  if (return_code == 0) {
    rtos::debug_printf("Starting Scheduler...\n");

    constexpr uint32_t SYSTICK_RELOAD_TICKS = 15999U;
    task_manager.startScheduler(SYSTICK_RELOAD_TICKS);
  }

  // we only reach here if rtos_app_main failed or startScheduler unexpectedly returned
  rtos::debug_printf("User application exited with code: %d\n", return_code);

  // mask IRQs so no handler runs against an exited kernel
  __asm__ volatile("cpsid i");
  while (1) {
    __asm__ volatile("wfi");
  }
}