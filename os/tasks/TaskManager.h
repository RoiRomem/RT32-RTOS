#pragma once
#include "PriorityBitmap.h"
#include "Task.h"
#include "IdleTask.h"
#include "../arch/CriticalSection.h"

class TaskManager {
  static constexpr std::size_t MAX_TASKS = 32;

public:
  void init();
  bool registerTask(Task &task);
  bool deleteTask(Task &task);

  bool suspend(Task &task);
  bool resume(Task &task);

private:
  Task *tasks_[MAX_TASKS]{};
  std::size_t taskCount_ = 0;
  PriorityBitmap priorityBitmap_{};
  IdleTask idleTask_{nullptr, nullptr, 256, 31};

  bool isRegistered(const Task &task) const;
};