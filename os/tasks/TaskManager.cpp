#include "TaskManager.h"

void TaskManager::init() {
    taskCount_ = 0;
    priorityBitmap_.init();
    for (auto &task : tasks_) {
        task = nullptr;
    }
}


bool TaskManager::registerTask(Task &task) {
    if (taskCount_ >= MAX_TASKS)
        return false;
    if (isRegistered(task))
        return false;
    CriticalSectionId id = CriticalSection::enterCritical();

    task.taskId_ = taskCount_;
    tasks_[taskCount_++] = &task;

    TCB &tcb = *task.getTCB();
    tcb.state = TaskState::Ready;
    if (!priorityBitmap_.insertReady(&tcb)) {
        // Rollback registration
        --taskCount_;
        tasks_[task.taskId_] = nullptr;
        CriticalSection::exitCritical(id);
        return false;
    }
    CriticalSection::exitCritical(id);
    return true;
}

bool TaskManager::deleteTask(Task &task)
{
  const CriticalSectionId id = CriticalSection::enterCritical();

  if (!isRegistered(task) || &task == &idleTask_) {
    CriticalSection::exitCritical(id);
    return false;
  }

  TCB &tcb = *task.getTCB();
  if (!priorityBitmap_.removeReady(&tcb))
  {
    tcb.prev = nullptr;
    tcb.next = nullptr;
  }

  tcb.state = TaskState::Dormant;
  const std::size_t idx = task.taskId_;

  tasks_[idx] = nullptr;
  task.taskId_ = 0;

  CriticalSection::exitCritical(id);
  return true;
}

bool TaskManager::suspend(Task &task) {
  if (!isRegistered(task))
    return false;
  TCB &tcb = *task.getTCB();
  if (tcb.state != TaskState::Ready && tcb.state != TaskState::Running)
    return false;
  if (!priorityBitmap_.removeReady(&tcb))
    return false;
  CriticalSectionId id = CriticalSection::enterCritical();
  tcb.state = TaskState::Suspended;
  CriticalSection::exitCritical(id);
  return true;
}

bool TaskManager::resume(Task &task) {
  if (!isRegistered(task))
    return false;
  TCB &tcb = *task.getTCB();
  if (tcb.state != TaskState::Suspended)
    return false;
  if (!priorityBitmap_.insertReady(&tcb))
    return false;
  CriticalSectionId id = CriticalSection::enterCritical();
  tcb.state = TaskState::Ready;
  CriticalSection::exitCritical(id);
  return true;
}

bool TaskManager::isRegistered(const Task &task) const {
  return task.taskId_ < MAX_TASKS && tasks_[task.taskId_] == &task;
}