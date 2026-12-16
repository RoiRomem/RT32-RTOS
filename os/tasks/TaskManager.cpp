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

    task.taskId_ = taskCount_;
    tasks_[taskCount_++] = &task;

    TCB &tcb = *task.getTCB();
    tcb.state = TaskState::Ready;
    if (!priorityBitmap_.insertReady(&tcb)) {
        // Rollback registration
        --taskCount_;
        tasks_[task.taskId_] = nullptr;
        return false;
    }

    return true;
}

void TaskManager::switchTask(Task &curr)
{
  const uint32_t id = CriticalSection::enterCritical();

  saveContext(curr.getTCB());
  TCB* nextTask = priorityBitmap_.getHighest();
  restoreContext(nextTask);

  CriticalSection::exitCritical(id);

  return;
}

bool TaskManager::suspend(Task &task) {
  if (!isRegistered(task))
    return false;
  TCB &tcb = *task.getTCB();
  if (tcb.state != TaskState::Ready && tcb.state != TaskState::Running)
    return false;
  if (!priorityBitmap_.removeReady(&tcb))
    return false;
  tcb.state = TaskState::Suspended;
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
  tcb.state = TaskState::Ready;
  return true;
}

bool TaskManager::isRegistered(const Task &task) const {
  return task.taskId_ < MAX_TASKS && tasks_[task.taskId_] == &task;
}