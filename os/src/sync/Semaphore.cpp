#include "../../include/rtos/sync.h"
#include "../../include/rtos/tasks.h"

extern "C" {
extern rtos::unsafe::TCB *current_tcb;
}

constexpr rtos::Semaphore::Semaphore(BinaryTag, uint32_t initial)
    : count_(initial), maxCount_(1), waitHead_(nullptr) {}

constexpr rtos::Semaphore::Semaphore(CountingTag, uint32_t max_count,
                                     uint32_t initial)
    : count_(initial), maxCount_(max_count), waitHead_(nullptr) {}

void rtos::Semaphore::insertIntoWaitList(unsafe::TCB *tcb) {
  if (waitHead_ == nullptr) {
    current_tcb->next = current_tcb;
    current_tcb->prev = current_tcb;
    waitHead_ = current_tcb;
  } else {
    auto *tail = waitHead_->prev;
    current_tcb->next = waitHead_;
    current_tcb->prev = tail;
    tail->next = current_tcb;
    waitHead_->prev = current_tcb;
    waitHead_ = current_tcb;
  }
}

void rtos::Semaphore::wait() {
  CriticalGuard guard;

  if (count_ > 0) {
    // we have enough resources, just decrement and return
    --count_;
    return;
  }

  // we don't have enough resources, block the current task
  insertIntoWaitList(current_tcb);
  TaskManager::triggerContextSwitch();
}

void rtos::Semaphore::wait(uint32_t timeout_ticks) {
  // todo: implement timeout logic
}

void rtos::Semaphore::signal() {
  CriticalGuard guard;

  if (waitHead_ != nullptr) {
    // oldest task is the tail
    auto *tcb = waitHead_->prev;

    if (tcb == waitHead_) {
      waitHead_ = nullptr;
    } else {
      // unlink the tail
      tcb->prev->next = tcb->next;
      tcb->next->prev = tcb->prev;
    }

    task_manager.wakeTask(tcb);
    TaskManager::triggerContextSwitch();
  } else {
    if (count_ < maxCount_) {
      ++count_;
    }
  }
}