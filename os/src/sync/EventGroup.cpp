#include "../../include/rtos/sync.h"
#include "../../include/rtos/tasks.h"

extern "C" {
extern rtos::unsafe::TCB *current_tcb;
}

void rtos::EventGroup::set(uint32_t mask) {
  // this is itay's
  // critical section this
  // update bitmask_

  // loop through waitHead_ (save next before removing):
  //   if wait condition matches (waitAll ? all bits : any bit):
  //     save bitmask_ to tcb->waitResult
  //     mark bits to clear if tcb->clearOnExit
  //     unlink tcb from waitHead_
  //     move tcb back to Ready queue

  // clear marked bits from bitmask_
  // trigger context switch if we woke someone higher priority
}

void rtos::EventGroup::setBit(bool value, uint8_t index) {
  if (index >= 32) {
    return;
  }

  CriticalGuard guard;

  uint32_t mask = 1U << index;
  uint32_t newBitmask = value ? (bitmask_ | mask) : (bitmask_ & ~mask);

  set(newBitmask);
}

uint32_t rtos::EventGroup::waitBits(uint32_t mask, bool waitAll,
                                    bool clearOnExit) {
  {
    CriticalGuard guard;

    if ((waitAll && (bitmask_ & mask) == mask) ||
        (!waitAll && (bitmask_ & mask) != 0)) {
      uint32_t result = bitmask_;
      if (clearOnExit) {
        bitmask_ &= ~mask;
      }
      return result;
    }

    current_tcb->waitMask = mask;
    current_tcb->waitAll = waitAll;
    current_tcb->clearOnExit = clearOnExit;
    current_tcb->state = unsafe::TaskState::Blocked;

    current_tcb->prev = nullptr;
    current_tcb->next = waitHead_;
    if (waitHead_ != nullptr) {
      waitHead_->prev = current_tcb;
    }
    waitHead_ = current_tcb;

    TaskManager::triggerContextSwitch();
  }

  return current_tcb->waitResult;
}