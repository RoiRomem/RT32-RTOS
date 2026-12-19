#include "system.h"
#include "../../include/rtos.h"
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

extern "C" void __libc_init_array(void);
// extern "C" void* __dso_handle __attribute__((weak)) = nullptr;

extern "C" {
void _init() {}
void _fini() {}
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
  rtos::debug_printf("Initializing C++ Runtime (Global Constructors)...\n");

  __libc_init_array();

  rtos::debug_printf("Initializing Global Memory Pool...\n");
  g_global_ipc_pool.init(g_global_storage, GLOBAL_MEMPOOL_BLOCK_SIZE,
                         GLOBAL_MEMPOOL_BLOCK_COUNT);

  rtos::debug_printf("OS Kernel Initialized Successfully!\n");

  int return_code = 0;

  return_code = rtos_app_main();

  rtos::debug_printf("User application exited with code: %d\n", return_code);

  while (1) {
    __asm__ volatile("wfi");
  }
}