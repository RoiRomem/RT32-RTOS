#include "../../include/rtos/util.h"
#include "../../include/rtos/memory.h"
#include "systemConstants.h"

alignas(4) static uint8_t g_global_storage[GLOBAL_MEMPOOL_STORAGE_SIZE];
inline rtos::unsafe::MemPool g_global_ipc_pool;

inline void* galloc() {
    return g_global_ipc_pool.allocate();
}

inline void gfree(void* ptr) {
    g_global_ipc_pool.free(ptr);
}