#include "TaskManager.h"
#include <cstddef>

static_assert(offsetof(TCB, stackPointer) == 0, "TCB::stackPointer must be at offset 0 for PendSV_Handler");

TaskManager task_manager;

extern "C" {
  TCB *current_tcb = nullptr;

  void get_next_tcb() {
    task_manager.get_next_tcb();
  }
}

void TaskManager::init() {
  current_tcb = nullptr;
  taskCount_ = 0;
  priorityBitmap_.init();
  for (auto &task : tasks_) {
    task = nullptr;
  }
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
    tcb.state = TaskState::Dormant;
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
  if (tcb.state == TaskState::Ready) {
    priorityBitmap_.removeReady(&tcb);
  } else {
    tcb.prev = nullptr;
    tcb.next = nullptr;
  }

  tcb.state = TaskState::Dormant;
  tasks_[task.taskId_] = nullptr;
  task.taskId_ = 0;
  --taskCount_;

  if (&tcb == current_tcb) {
    triggerContextSwitch();
  }

  return true;
}

void TaskManager::get_next_tcb() {
  CriticalGuard guard;

  TCB *outgoing = current_tcb;
  if (outgoing != nullptr && outgoing->state == TaskState::Running) {
    outgoing->state = TaskState::Ready;
    priorityBitmap_.insertReady(outgoing);
  }

  TCB *next = priorityBitmap_.getHighest();
  if (next != nullptr) {
    next->state = TaskState::Running;
    current_tcb = next;
  }
}

bool TaskManager::suspend(Task &task) {
  CriticalGuard guard;

  if (!isRegistered(task) || &task == &idleTask_) {
    return false;
  }

  TCB &tcb = *task.getTCB();
  if (tcb.state == TaskState::Ready) {
    if (!priorityBitmap_.removeReady(&tcb)) {
      return false;
    }
  } else if (tcb.state != TaskState::Running) {
    return false;
  }

  tcb.state = TaskState::Suspended;

  if (&tcb == current_tcb) {
    triggerContextSwitch();
  }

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

void TaskManager::triggerContextSwitch() {
  constexpr uint32_t SCB_ICSR_ADDR = 0xE000ED04UL;
  constexpr uint32_t PENDSVSET_BIT = (1UL << 28);
  *reinterpret_cast<volatile uint32_t *>(SCB_ICSR_ADDR) = PENDSVSET_BIT;
}