#include "../debug/debug.h"
#include "../memory/MemPool.h"
#include "systemConstants.h"

alignas(4) static uint8_t g_global_storage[GLOBAL_MEMPOOL_STORAGE_SIZE];
inline MemPool g_global_ipc_pool;

inline void* galloc() {
    return g_global_ipc_pool.allocate();
}

inline void gfree(void* ptr) {
    g_global_ipc_pool.free(ptr);
}