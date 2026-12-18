#pragma once
#include "../memory/MemPool.h"
#include "TCB.h"

class TaskManager;

class Task {
public:
  Task(void* storage, uint32_t* stack_buf, std::size_t stack_words, uint8_t priority = 1);
  virtual ~Task() = default;
  virtual void init() {}
  virtual void Routine() = 0;
  virtual void end() {}

  void initStack();

  TCB* getTCB() { return &tcb_; }
  const TCB* getTCB() const { return &tcb_; }

protected:
  void *alloc();
  void free(void *ptr);

private:
    MemPool memPool;
    TCB tcb_{};

    uint32_t taskId_{0};

    friend class TaskManager;
};

extern "C" void task_trampoline(void* task_ptr);