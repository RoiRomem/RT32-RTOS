#pragma once
#include <cstddef>
#include <cstdint>

namespace rtos {
namespace unsafe {
// a simple implementation of a memory pool for general use throught the OS,
// this shouldn't be accessed directly by user code, instead use the Task class
// to allocate memory for tasks and through global OS calls
class MemPool {
private:
  uint8_t *buffer;
  std::size_t blockSize;
  std::size_t blockCount;
  void *freeListHead;

public:
  // initialize the memory pool with a given buffer, block size, and block count
  void init(void *storage, std::size_t blockSize, std::size_t blockCount);
  // allocate a single block from the memory pool
  void *allocate();
  // free a previously allocated block back to the memory pool
  void free(void *ptr);
};
} // namespace unsafe
} // namespace rtos