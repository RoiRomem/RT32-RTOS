#pragma once
#include "memory.h"
#include "sync.h"
#include <cstddef>
#include <cstdint>

extern "C" void wake_expired_tasks();

namespace rtos {

class Task;
template <std::size_t StackWords = 256>
class StaticTask;
class TaskManager;

namespace unsafe {

class IdleTask;
class RawTask;

enum class TaskState : uint8_t {
  Dormant,
  Ready,
  Running,
  Blocked,
  Suspended,
};

struct TCB {
  uint32_t* stackPointer = nullptr; /* saved PSP (top of task stack) */
  uint32_t* stackBase = nullptr;    /* base of task stack */
  std::size_t stackWords = 0;
  uint8_t priority = 0;
  uint32_t wakeTick = 0;
  TaskState state = TaskState::Dormant;
  uint32_t waitMask = 0U;
  bool waitAll = false;
  bool clearOnExit = false;
  uint32_t waitResult = 0U;
  bool doneWaiting = false;
  TCB* next = nullptr;
  TCB* prev = nullptr;
};

class PriorityBitmap {
public:
  static constexpr uint8_t PRIORITY_COUNT = 32;

  void init();
  bool insertReady(TCB* task);
  bool removeReady(TCB* task);
  TCB* getHighest() const;

  bool isAlone() const;

private:
  uint32_t bitmap_ = 0;
  TCB* readyLists_[PRIORITY_COUNT]{};
  TCB* readyListsTail_[PRIORITY_COUNT]{};

  void setBit(uint8_t priority);
  void clearBit(uint8_t priority);
};

template <std::size_t StackWords>
struct StackStorage {
  static_assert(StackWords >= 18, "Task stack must be at least 18 words");
  alignas(8) uint32_t buf[StackWords]; /* no {} so ctor skips redundant zeroing */
};

} /* namespace unsafe */

class Task {
public:
  virtual ~Task() = default;

  Task(const Task&) = delete;
  Task& operator=(const Task&) = delete;

  virtual void init() {}
  virtual void Routine() = 0;
  virtual void end() {}

  void initStack();

  unsafe::TCB* getTCB() noexcept { return &tcb_; }
  const unsafe::TCB* getTCB() const noexcept { return &tcb_; }

protected:
  void* alloc();
  void free(void* ptr);
  void yield();
  void sleep(uint32_t ticks);
  bool setPriority(uint8_t prio);

private:
  Task(void* storage, uint32_t* stack_buf, std::size_t stack_words, uint8_t priority = 1);

  unsafe::MemPool memPool_{};
  unsafe::TCB tcb_{};
  uint32_t taskId_{0xFFFFFFFFU}; /* unregistered sentinel */

  template <std::size_t>
  friend class StaticTask;
  friend class unsafe::IdleTask;
  friend class unsafe::RawTask;
  friend class TaskManager;
};

/*
 * task with its own compile-time sized, 8-byte aligned stack.
 * StackStorage must come before Task so buf exists before Task's ctor runs.
 */
template <std::size_t StackWords>
class StaticTask : private unsafe::StackStorage<StackWords>, public Task {
public:
  explicit StaticTask(uint8_t priority = 1, void* storage = nullptr)
      : Task(storage, this->buf, StackWords, priority) {}
};

namespace unsafe {

/* explicit opt-in for manual stack buffers (CCMRAM, MPU regions, arenas, etc.) */
class RawTask : public Task {
public:
  RawTask(void* storage, uint32_t* stack_buf, std::size_t stack_words, uint8_t priority = 1)
      : Task(storage, stack_buf, stack_words, priority) {}
};

class IdleTask final : public rtos::Task {
public:
  /* explicit public ctor: using Task::Task would stay private */
  IdleTask(void* storage, uint32_t* stack_buf, std::size_t stack_words, uint8_t priority)
      : Task(storage, stack_buf, stack_words, priority) {}

  void Routine() override {
    while (true) {
      __asm__ volatile("wfi");
    }
  }
};

} /* namespace unsafe */

class TaskManager {
public:
  static constexpr std::size_t MAX_TASKS = 32;
  static constexpr uint8_t IDLE_PRIORITY = 31;
  static constexpr unsigned int IDLE_STACK_WORDS = 256;
  static constexpr uint8_t MIN_PRIORITY = 31;

  void init();
  void startScheduler(uint32_t reload_ticks);
  bool registerTask(Task& task);
  bool deleteTask(Task& task);

  void get_next_tcb();

  bool suspend(Task& task);
  bool resume(Task& task);
  void onTaskFinished(Task& task);
  static void triggerContextSwitch();

  bool isOneTask();

private:
  Task* tasks_[MAX_TASKS]{};
  std::size_t taskCount_ = 0;
  unsafe::PriorityBitmap priorityBitmap_{};
  rtos::unsafe::TCB *sleepListHead_ = nullptr;

  alignas(8) uint32_t idleStack_[IDLE_STACK_WORDS]{};
  unsafe::IdleTask idleTask_{nullptr, idleStack_, IDLE_STACK_WORDS, IDLE_PRIORITY};

  bool isRegistered(const Task& task) const;
  bool blockTask(unsafe::TCB& task) const;
  void addToSleepList(rtos::unsafe::TCB *tcb);
  void removeFromSleepList(rtos::unsafe::TCB *tcb);
  void wakeExpiredTasks();
  void sleepCurrent(uint32_t ticks);
  void wakeTask(unsafe::TCB* tcb);

  bool setPriority(Task& task, uint8_t newPrio);

  friend void ::wake_expired_tasks();
  friend Task;
  friend EventGroup;
  friend Semaphore;
};

extern TaskManager task_manager;

} /* namespace rtos */
