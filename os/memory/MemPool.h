#pragma once
#include <cstdint>

class MemPool {
private:
    uint8_t* buffer;
    std::size_t blockSize;
    std::size_t blockCount;
    void* freeListHead;
public:
    // initialize the memory pool with a given buffer, block size, and block count
    void init(void* poolPointer, std::size_t blockSize, std::size_t blockCount);
    // allocate a single block from the memory pool
    void* allocate();
    // free a previously allocated block back to the memory pool
    void free(void* ptr);
};