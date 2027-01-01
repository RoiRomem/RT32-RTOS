#include "../../include/rtos/tasks.h"
#include "../../include/rtos/sync.h"
#include "../../include/rtos/time.h"
#include <cstddef>

static_assert(offsetof(rtos::unsafe::TCB, stackPointer) == 0,
              "TCB::stackPointer must be at offset 0 for PendSV_Handler");

namespace rtos {
rtos::TaskManager task_manager;
}
extern "C" {
  rtos::unsafe::TCB *current_tcb = nullptr;

  void get_next_tcb() {
    rtos::task_manager.get_next_tcb();
  }

  bool needs_context_switch() {
    return !rtos::task_manager.isOneTask();
  }

  void wake_expired_tasks() {
    rtos::task_manager.wakeExpiredTasks();
  }
}

void rtos::TaskManager::init() {
  current_tcb = nullptr;
  taskCount_ = 0;
  priorityBitmap_.init();
  for (auto &task : tasks_) {
    task = nullptr;
  }
  registerTask(idleTask_);
}

extern "C" void rtos_start_systick_raw(uint32_t reload_ticks);
extern "C" void rtos_launch_first_task(uint32_t *psp);

void rtos::TaskManager::startScheduler(uint32_t reload_ticks) {
  __asm__ volatile("cpsid i");
  get_next_tcb();

  if (current_tcb == nullptr || current_tcb->stackPointer == nullptr) {
    __asm__ volatile("bkpt #0");
    while (1) {}
  }

  rtos_start_systick_raw(reload_ticks);
  rtos_launch_first_task(current_tcb->stackPointer);
}

bool rtos::TaskManager::registerTask(Task &task) {
  rtos::CriticalGuard guard;

  if (taskCount_ >= MAX_TASKS || isRegistered(task)) {
    return false;
  }

  rtos::unsafe::TCB *tcbPtr = task.getTCB();
  if (tcbPtr == nullptr) {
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

  rtos::unsafe::TCB &tcb = *tcbPtr;
  task.initStack();
  tcb.state = rtos::unsafe::TaskState::Ready;
  if (!priorityBitmap_.insertReady(&tcb)) {
    --taskCount_;
    tasks_[slot] = nullptr;
    task.taskId_ = MAX_TASKS;
    tcb.state = rtos::unsafe::TaskState::Dormant;
    return false;
  }

  return true;
}

bool rtos::TaskManager::deleteTask(Task &task) {
  rtos::CriticalGuard guard;

  if (!isRegistered(task) || &task == &idleTask_) {
    return false;
  }

  rtos::unsafe::TCB &tcb = *task.getTCB();
  if (tcb.state == rtos::unsafe::TaskState::Ready) {
    priorityBitmap_.removeReady(&tcb);
  } else {
    tcb.prev = nullptr;
    tcb.next = nullptr;
  }

  tcb.state = rtos::unsafe::TaskState::Dormant;
  tasks_[task.taskId_] = nullptr;
  task.taskId_ = MAX_TASKS;
  --taskCount_;

  if (&tcb == current_tcb) {
    triggerContextSwitch();
  }

  return true;
}

void rtos::TaskManager::get_next_tcb() {
  rtos::CriticalGuard guard;

  rtos::unsafe::TCB *outgoing = current_tcb;
  if (outgoing != nullptr && outgoing->state == rtos::unsafe::TaskState::Running) {
    outgoing->state = rtos::unsafe::TaskState::Ready;
    priorityBitmap_.insertReady(outgoing);
  }

  rtos::unsafe::TCB *next = priorityBitmap_.getHighest();
  if (next != nullptr) {
    priorityBitmap_.removeReady(next);
    next->state = rtos::unsafe::TaskState::Running;
    current_tcb = next;
    return;
  }

  rtos::unsafe::TCB *idle = idleTask_.getTCB();
  if (idle->state == rtos::unsafe::TaskState::Ready) {
    priorityBitmap_.removeReady(idle);
  }
  idle->state = rtos::unsafe::TaskState::Running;
  current_tcb = idle;
}

bool rtos::TaskManager::setPriority(Task &task, uint8_t newPrio)
{
  if (newPrio > MIN_PRIORITY || !isRegistered(task))
    return false;
  
  rtos::CriticalGuard guard;

  unsafe::TCB* tcb = task.getTCB();
  if (tcb->priority == newPrio)
    // nothing to change
    return true;
  
  if (tcb->state == unsafe::TaskState::Ready)
  {
    priorityBitmap_.removeReady(tcb);
  }
  tcb->priority = newPrio;
  if (tcb->state == unsafe::TaskState::Ready)
  {
    priorityBitmap_.insertReady(tcb);
  }

  if (tcb->state == unsafe::TaskState::Running || (current_tcb != nullptr) && (newPrio < current_tcb->priority))
  {
    triggerContextSwitch();
  }

  return true;
}

bool rtos::TaskManager::suspend(Task &task)
{
    rtos::CriticalGuard guard;

    if (!isRegistered(task) || &task == &idleTask_)
    {
        return false;
    }

    rtos::unsafe::TCB &tcb = *task.getTCB();
    if (tcb.state != rtos::unsafe::TaskState::Ready &&
        tcb.state != rtos::unsafe::TaskState::Running)
    {
        return false;
    }

    if (tcb.state == rtos::unsafe::TaskState::Ready)
    {
        priorityBitmap_.removeReady(&tcb);
    }
    tcb.state = rtos::unsafe::TaskState::Suspended;

    if (&tcb == current_tcb)
    {
        triggerContextSwitch();
    }

    return true;
}

void rtos::TaskManager::sleepCurrent(uint32_t ticks) {
  if (ticks == 0U) {
    triggerContextSwitch();
    return;
  }

  unsafe::CriticalSection cs;
  if (current_tcb == nullptr) {
    return;
  }

  current_tcb->wakeTick = unsafe::gTickCount + ticks;
  current_tcb->state = unsafe::TaskState::Blocked; // reuse Blocked

  addToSleepList(current_tcb);

  triggerContextSwitch();
}
void rtos::TaskManager::wakeTask(unsafe::TCB *tcb) {
  tcb->state = rtos::unsafe::TaskState::Ready;
  priorityBitmap_.insertReady(tcb);
}

void rtos::TaskManager::onTaskFinished(Task &task) {
  bool isCurrent = false;
  {
    rtos::CriticalGuard guard;

    if (!isRegistered(task) || &task == &idleTask_) {
      return;
    }

    rtos::unsafe::TCB &tcb = *task.getTCB();
    if (tcb.state == rtos::unsafe::TaskState::Ready) {
      priorityBitmap_.removeReady(&tcb);
    } else {
      tcb.prev = nullptr;
      tcb.next = nullptr;
    }

    tcb.state = rtos::unsafe::TaskState::Dormant;
    tasks_[task.taskId_] = nullptr;
    task.taskId_ = MAX_TASKS;
    --taskCount_;

    isCurrent = (&tcb == current_tcb);
    if (isCurrent) {
      triggerContextSwitch();
    }
  }

  if (isCurrent) {
    // wait for pendSV to switch away, never return from task_trampoline
    while (true) {
      __asm__ volatile("wfi");
    }
  }
}

bool rtos::TaskManager::resume(Task &task) {
  rtos::CriticalGuard guard;

  if (!isRegistered(task)) {
    return false;
  }

  rtos::unsafe::TCB &tcb = *task.getTCB();
  if (tcb.state != rtos::unsafe::TaskState::Suspended) {
    return false;
  }

  tcb.state = rtos::unsafe::TaskState::Ready;
  if (!priorityBitmap_.insertReady(&tcb)) {
    tcb.state = rtos::unsafe::TaskState::Suspended;
    return false;
  }

  return true;
}

bool rtos::TaskManager::isRegistered(const Task &task) const {
  return task.taskId_ < MAX_TASKS && tasks_[task.taskId_] == &task;
}

bool rtos::TaskManager::blockTask(unsafe::TCB& task) const {
  rtos::CriticalGuard guard;

  if (task.state != rtos::unsafe::TaskState::Running) {
    return false;
  }

  task.state = rtos::unsafe::TaskState::Blocked;

  triggerContextSwitch();
  return true;
}

void rtos::TaskManager::triggerContextSwitch() {
  constexpr uint32_t SCB_ICSR_ADDR = 0xE000ED04UL;
  constexpr uint32_t PENDSVSET_BIT = (1UL << 28);
  *reinterpret_cast<volatile uint32_t *>(SCB_ICSR_ADDR) = PENDSVSET_BIT;
  __asm__ volatile("dsb" ::: "memory");
  __asm__ volatile("isb");
}

bool rtos::TaskManager::isOneTask() {
  return priorityBitmap_.isAlone();
}

void rtos::TaskManager::addToSleepList(rtos::unsafe::TCB *tcb) {
  tcb->prev = nullptr;
  tcb->next = sleepListHead_;
  if (sleepListHead_ != nullptr) {
    sleepListHead_->prev = tcb;
  }
  sleepListHead_ = tcb;
}

void rtos::TaskManager::removeFromSleepList(rtos::unsafe::TCB *tcb) {
if (tcb->prev != nullptr) {
    tcb->prev->next = tcb->next;
  } else {
    sleepListHead_ = tcb->next;
  }

  if (tcb->next != nullptr) {
    tcb->next->prev = tcb->prev;
  }

  tcb->prev = nullptr;
  tcb->next = nullptr;
}

void rtos::TaskManager::wakeExpiredTasks() {
  CriticalGuard cs;

  rtos::unsafe::TCB *tcb = sleepListHead_;
  while (tcb != nullptr) {
    auto *next = tcb->next;

    if (static_cast<int32_t>(unsafe::gTickCount - tcb->wakeTick) >= 0) {
      removeFromSleepList(tcb);
      wakeTask(tcb);
    }

    tcb = next;
  }
}