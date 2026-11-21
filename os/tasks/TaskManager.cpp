#include "TaskManager.h"

bool TaskManager::registerTask(Task &task) { return {}; }

bool TaskManager::suspend(Task &task) {
    if (!isRegistered(task)) return false;
    TCB& tcb = *task.getTCB();
    if (tcb.state != TaskState::Ready && tcb.state != TaskState::Running) return false;
    tcb.state = TaskState::Suspended;
    return true;
}
bool TaskManager::resume(Task &task) {
    if (!isRegistered(task)) return false;
    TCB& tcb = *task.getTCB();
    if (tcb.state != TaskState::Suspended) return false;
    tcb.state = TaskState::Ready;
    return true;
}

bool TaskManager::isRegistered(const Task &task) const {
  return task.taskId_ < MAX_TASKS && tasks_[task.taskId_] == &task;
}