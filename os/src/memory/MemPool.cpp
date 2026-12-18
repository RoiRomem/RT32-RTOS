#include "../../include/rtos/memory.h"

void rtos::unsafe::MemPool::init(void* storage, std::size_t blockSize, std::size_t blockCount) {
    this->buffer = static_cast<uint8_t*>(storage);
    this->blockSize = blockSize;
    this->blockCount = blockCount;

    uint8_t* currentBlock = buffer;
    for (std::size_t i = 0; i < blockCount; ++i) {
        void** nextSlot = reinterpret_cast<void**>(currentBlock);
        if (i < blockCount - 1) {
            *nextSlot = currentBlock + blockSize; // point to the next block
        } else {
            *nextSlot = nullptr; // last block points to nullptr
        }
        freeListHead = buffer; // head of the free list is the first block   
    }
}

void* rtos::unsafe::MemPool::allocate() {
    if (freeListHead == nullptr) {
        return nullptr; // no free blocks available
    }

    void* allocatedBlock = freeListHead;
    freeListHead = *reinterpret_cast<void**>(freeListHead); // move head to the next free block
    return allocatedBlock;
}

void rtos::unsafe::MemPool::free(void* ptr) {
    if (ptr == nullptr) {
        return; // ignore null pointers
    }

    *reinterpret_cast<void**>(ptr) = freeListHead; // point the freed block to the current head
    freeListHead = ptr; // update head to the newly freed block
}