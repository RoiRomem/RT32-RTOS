#pragma once
#include "PriorityBitmap.h"
#include "Task.h"
#include "criticalSection.h"

void saveContext(TCB* current);
void restoreContext(TCB* current);

class TaskManager {
  static constexpr std::size_t MAX_TASKS = 32;

public:
  void init();
  bool registerTask(Task &task);
  void switchTask(Task &curr);

  bool suspend(Task &task);
  bool resume(Task &task);

private:
  Task *tasks_[MAX_TASKS]{};
  std::size_t taskCount_ = 0;
  PriorityBitmap priorityBitmap_{};

  bool isRegistered(const Task &task) const;
};