#pragma once
#include "../memory/MemPool.h"
#include <cstdint>

class Task {
public:
  virtual void init() = 0;
  virtual void Routine() = 0;
  virtual void end() = 0;

protected:
  void *alloc();
  void free(void *ptr);

private:
    MemPool memPool;
};