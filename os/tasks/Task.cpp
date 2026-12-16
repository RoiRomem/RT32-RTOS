#include "Task.h"
#include "../arch/systemConstants.h"
#include "../arch/CriticalSection.h"

Task::Task(void *storage, uint32_t *stack_buf, std::size_t stack_words,
           uint8_t priority)
    : tcb_{
          .stackPointer = nullptr,
          .stackBase = stack_buf,
          .stackWords = stack_words,
          .priority = priority,
          .wakeTick = 0,
          .state = TaskState::Dormant,
          .next = nullptr,
          .prev = nullptr
      } {
  if (storage != nullptr) {
    memPool.init(storage, TASK_MEMPOOL_BLOCK_SIZE, TASK_MEMPOOL_BLOCK_COUNT);
  }
}

void *Task::alloc() { 
  CriticalSectionId criticalSection = CriticalSection::enterCritical();
  void* ptr = memPool.allocate(); 
  CriticalSection::exitCritical(criticalSection);
  return ptr;
}

void Task::free(void *ptr) { memPool.free(ptr); }

extern "C" void task_trampoline(void* task_ptr) {
  auto* task = static_cast<Task*>(task_ptr);

  task->init();
  task->Routine();
  task->end();

  task->getTCB()->state = TaskState::Dormant; // temporary solution, should be handled by TaskManager
  while (true) {
    __asm__ volatile("wfi");
  }
}