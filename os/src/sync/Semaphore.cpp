#include "../../include/rtos/sync.h"
#include "../../include/rtos/tasks.h"
#include "../../include/rtos/time.h"

extern "C" {
extern rtos::unsafe::TCB *current_tcb;
}

namespace {
struct SemaphoreWaitContext {
  rtos::Semaphore *sem;
  rtos::unsafe::TCB *tcb;
  bool timed_out;
};
} // namespace

constexpr rtos::Semaphore::Semaphore(BinaryTag, uint32_t initial)
    : count_(initial), maxCount_(1), waitHead_(nullptr) {}

constexpr rtos::Semaphore::Semaphore(CountingTag, uint32_t max_count,
                                     uint32_t initial)
    : count_(initial), maxCount_(max_count), waitHead_(nullptr) {}

void rtos::Semaphore::insertIntoWaitList(unsafe::TCB *tcb) {
  if (waitHead_ == nullptr) {
    tcb->next = tcb;
    tcb->prev = tcb;
  } else {
    auto *tail = waitHead_->prev;
    tcb->next = waitHead_;
    tcb->prev = tail;
    tail->next = tcb;
    waitHead_->prev = tcb;
  }
  waitHead_ = tcb;
}

void rtos::Semaphore::removeFromWaitList(unsafe::TCB *tcb) {
  if (waitHead_ == nullptr || tcb == nullptr) {
    return;
  }

  if (tcb->next == tcb) {
    waitHead_ = nullptr;
  } else {
    tcb->prev->next = tcb->next;
    tcb->next->prev = tcb->prev;
    if (waitHead_ == tcb) {
      waitHead_ = tcb->next;
    }
  }

  tcb->next = nullptr;
  tcb->prev = nullptr;
}

void rtos::Semaphore::onSemaphoreTimeout(void *arg) {
  CriticalGuard guard;
  auto *ctx = static_cast<SemaphoreWaitContext *>(arg);

  if (ctx->tcb->state == unsafe::TaskState::Blocked) {
    ctx->timed_out = true;
    ctx->sem->removeFromWaitList(ctx->tcb);
    task_manager.wakeTask(ctx->tcb);
    TaskManager::triggerContextSwitch();
  }
}

bool rtos::Semaphore::wait() {
  CriticalGuard guard;

  if (count_ > 0) {
    --count_;
    return true;
  }

  insertIntoWaitList(current_tcb);
  TaskManager::triggerContextSwitch();
  return true;
}

bool rtos::Semaphore::wait(uint32_t timeout_ticks) {
  SemaphoreWaitContext ctx{this, current_tcb, false};
  TimerHandle handle = TimerManager<RTOS_MAX_TIMERS>::kInvalidHandle;

  {
    CriticalGuard guard;

    if (count_ > 0) {
      --count_;
      return true;
    }

    if (timeout_ticks == 0) {
      return false;
    }

    insertIntoWaitList(current_tcb);
    handle = timer_manager.startTimer(timeout_ticks, false, onSemaphoreTimeout,
                                      &ctx);
    TaskManager::triggerContextSwitch();
  }

  {
    CriticalGuard guard;
    if (!ctx.timed_out) {
      timer_manager.stopTimer(handle);
    }
  }

  return !ctx.timed_out;
}

void rtos::Semaphore::signal() {
  CriticalGuard guard;

  if (waitHead_ != nullptr) {
    auto *tcb = waitHead_->prev; // oldest task is the tail
    removeFromWaitList(tcb);
    task_manager.wakeTask(tcb);
    TaskManager::triggerContextSwitch();
  } else if (count_ < maxCount_) {
    ++count_;
  }
}