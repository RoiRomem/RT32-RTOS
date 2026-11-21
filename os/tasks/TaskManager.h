#pragma once
#include "PriorityBitmap.h"
#include "Task.h"

class TaskManager {
  static constexpr std::size_t MAX_TASKS = 32;

public:
  TaskManager() = default;
  bool registerTask(Task &task);

  bool suspend(Task &task);
  bool resume(Task &task);

private:
  Task *tasks_[MAX_TASKS]{};
  std::size_t taskCount_ = 0;
  PriorityBitmap priorityBitmap_{};

  bool isRegistered(const Task &task) const;
};