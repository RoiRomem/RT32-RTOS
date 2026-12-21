#pragma once
#include "memory.h"
#include <cstddef>
#include <cstdint>

// Replace with your real MemPool header if Task keeps MemPool by value:
// #include "../../src/memory/MemPool.h"
class MemPool;

namespace rtos {

class Task;
class TaskManager;

namespace unsafe {

enum class TaskState : uint8_t {
  Dormant,
  Ready,
  Running,
  Blocked,
  Suspended,
};

struct TCB {
  uint32_t* stackPointer = nullptr; // saved PSP (top of task stack)
  uint32_t* stackBase = nullptr;    // base of task stack
  std::size_t stackWords = 0;
  uint8_t priority = 0;
  uint32_t wakeTick = 0;
  TaskState state = TaskState::Dormant;
  TCB* next = nullptr;
  TCB* prev = nullptr;
};

class PriorityBitmap {
public:
  static constexpr uint8_t PRIORITY_COUNT = 32;

  void init();
  bool insertReady(TCB* task);
  bool removeReady(TCB* task);
  TCB* getHighest();

private:
  uint32_t bitmap_ = 0;
  TCB* readyLists_[PRIORITY_COUNT]{};

  void setBit(uint8_t priority);
  void clearBit(uint8_t priority);
};

} // namespace unsafe

class Task {
public:
  Task(void* storage, uint32_t* stack_buf, std::size_t stack_words, uint8_t priority = 1);
  virtual ~Task() = default;

  virtual void init() {}
  virtual void Routine() = 0;
  virtual void end() {}

  void initStack();

  unsafe::TCB* getTCB() noexcept { return &tcb_; }
  const unsafe::TCB* getTCB() const noexcept { return &tcb_; }

protected:
  void* alloc();
  void free(void* ptr);

private:
  unsafe::MemPool memPool_{};
  unsafe::TCB tcb_{};
  uint32_t taskId_{0};

  friend class TaskManager;
};

namespace unsafe {

class IdleTask final : public rtos::Task {
public:
  using Task::Task;

  void Routine() override {
    while (true) {
      __asm__ volatile("wfi");
    }
  }
};

} // namespace unsafe

class TaskManager {
public:
  static constexpr std::size_t MAX_TASKS = 32;
  static constexpr uint8_t IDLE_PRIORITY = 31;
  static constexpr unsigned int IDLE_STACK_WORDS = 256;

  void init();
  void startScheduler(uint32_t reload_ticks);
  bool registerTask(Task& task);
  bool deleteTask(Task& task);

  void get_next_tcb();

  bool suspend(Task& task);
  bool resume(Task& task);
  void onTaskFinished(Task& task);

private:
  Task* tasks_[MAX_TASKS]{};
  std::size_t taskCount_ = 0;
  unsafe::PriorityBitmap priorityBitmap_{};

  alignas(8) uint32_t idleStack_[IDLE_STACK_WORDS]{};
  unsafe::IdleTask idleTask_{nullptr, idleStack_, IDLE_STACK_WORDS, IDLE_PRIORITY};

  bool isRegistered(const Task& task) const;
  static void triggerContextSwitch();
};

extern TaskManager task_manager;

} // namespace rtos