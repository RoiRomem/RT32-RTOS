#include "../../include/rtos.h"
#include "../arch/systemConstants.h"

alignas(8) uint8_t g_global_storage[GLOBAL_MEMPOOL_STORAGE_SIZE];
rtos::unsafe::MemPool g_global_ipc_pool;

void* rtos::alloc() {
    rtos::CriticalGuard guard;
    return g_global_ipc_pool.allocate();
}

void rtos::free(void* ptr) {
    rtos::CriticalGuard guard;
    g_global_ipc_pool.free(ptr);
}