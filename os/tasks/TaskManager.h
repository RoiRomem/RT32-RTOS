#pragma once
#include "PriorityBitmap.h"
#include "Task.h"
#include "idleTask.h"
#include "criticalSection.h"

class TaskManager {
  static constexpr std::size_t MAX_TASKS = 32;

public:
  void init();
  bool registerTask(Task &task);

  bool suspend(Task &task);
  bool resume(Task &task);
  
  bool deleteTask(Task &task);

private:
  Task *tasks_[MAX_TASKS]{};
  std::size_t taskCount_ = 0;
  PriorityBitmap priorityBitmap_{};
  
  alignas(8) uint8_t idlePoolStorage_[TASK_MEMPOOL_STORAGE_SIZE]{};
  alignas(8) uint32_t idleStack_[256]{};
  Idle idleTask_{idlePoolStorage_, idleStack_, 256, 31};

  bool isRegistered(const Task &task) const;
};