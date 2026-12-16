#include "TaskManager.h"

void TaskManager::init() {
  taskCount_ = 0;
  priorityBitmap_.init();
  for (auto &task : tasks_) {
    task = nullptr;
  }
  idleTask_.initStack();
  registerTask(idleTask_);
}

bool TaskManager::registerTask(Task &task) {
  CriticalGuard guard;

  if (taskCount_ >= MAX_TASKS || isRegistered(task)) {
    return false;
  }

  std::size_t slot = MAX_TASKS;
  for (std::size_t i = 0; i < MAX_TASKS; ++i) {
    if (tasks_[i] == nullptr) {
      slot = i;
      break;
    }
  }
  if (slot == MAX_TASKS) {
    return false;
  }

  task.taskId_ = slot;
  tasks_[slot] = &task;
  ++taskCount_;

  TCB &tcb = *task.getTCB();
  task.initStack();
  tcb.state = TaskState::Ready;
  if (!priorityBitmap_.insertReady(&tcb)) {
    --taskCount_;
    tasks_[slot] = nullptr;
    task.taskId_ = 0;
    return false;
  }

  return true;
}

bool TaskManager::deleteTask(Task &task) {
  CriticalGuard guard;

  if (!isRegistered(task) || &task == &idleTask_) {
    return false;
  }

  TCB &tcb = *task.getTCB();
  if (!priorityBitmap_.removeReady(&tcb)) {
    tcb.prev = nullptr;
    tcb.next = nullptr;
  }

  tcb.state = TaskState::Dormant;
  tasks_[task.taskId_] = nullptr;
  task.taskId_ = 0;
  --taskCount_;

  return true;
}

#include "TaskManager.h"

TaskManager task_manager;

extern "C" 
{
  TCB* current_tcb = nullptr;

  void get_next_tcb() { task_manager.get_next_tcb(); }
}

void TaskManager::get_next_tcb() {
  const uint32_t critId = CriticalSection::enterCritical();

  TCB* outgoing = current_tcb;
  if (outgoing != nullptr && outgoing->state == TaskState::Running) {
    outgoing->state = TaskState::Ready;
    priorityBitmap_.insertReady(outgoing);
  }

  TCB* next = priorityBitmap_.getHighest();
  if (next != nullptr) {
    next->state = TaskState::Running;
    current_tcb = next;
  }

  CriticalSection::exitCritical(critId);
}


bool TaskManager::suspend(Task &task) {
  CriticalGuard guard;

  if (!isRegistered(task) || &task == &idleTask_) {
    return false;
  }

  TCB &tcb = *task.getTCB();
  if (tcb.state != TaskState::Ready && tcb.state != TaskState::Running) {
    return false;
  }
  if (!priorityBitmap_.removeReady(&tcb)) {
    return false;
  }

  tcb.state = TaskState::Suspended;
  return true;
}

bool TaskManager::resume(Task &task) {
  CriticalGuard guard;

  if (!isRegistered(task)) {
    return false;
  }

  TCB &tcb = *task.getTCB();
  if (tcb.state != TaskState::Suspended) {
    return false;
  }
  if (!priorityBitmap_.insertReady(&tcb)) {
    return false;
  }

  tcb.state = TaskState::Ready;
  return true;
}

bool TaskManager::isRegistered(const Task &task) const {
  return task.taskId_ < MAX_TASKS && tasks_[task.taskId_] == &task;
}