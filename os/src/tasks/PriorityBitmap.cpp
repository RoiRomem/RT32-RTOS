#include "../../include/rtos/tasks.h"

void rtos::unsafe::PriorityBitmap::init() {
  bitmap_ = 0;
  for (auto &list : readyLists_) {
    list = nullptr;
  }
  for (auto &tail : readyListsTail_) {
    tail = nullptr;
  }
}

bool rtos::unsafe::PriorityBitmap::insertReady(rtos::unsafe::TCB *task) {
  if (task == nullptr || task->priority >= PRIORITY_COUNT) {
    return false;
  }

  const uint8_t prio = task->priority;
  // Already linked in readyLists_[prio] (or guard against stale pointers)
  if (task->state == rtos::unsafe::TaskState::Ready &&
      (task->prev != nullptr || task->next != nullptr ||
       readyLists_[prio] == task || readyListsTail_[prio] == task)) {
    return true;
  }

  rtos::unsafe::TCB *tail = readyListsTail_[prio];

  task->prev = tail;
  task->next = nullptr;

  if (tail != nullptr) {
    tail->next = task;
  } else {
    readyLists_[prio] = task;
  }

  readyListsTail_[prio] = task;
  task->state = rtos::unsafe::TaskState::Ready;
  setBit(prio);

  return true;
}

bool rtos::unsafe::PriorityBitmap::removeReady(rtos::unsafe::TCB *task) {
  if (task == nullptr || task->priority >= PRIORITY_COUNT) {
    return false;
  }

  const uint8_t prio = task->priority;
  rtos::unsafe::TCB *prev = task->prev;
  rtos::unsafe::TCB *next = task->next;

  // Validate endpoints before mutating links
  if (prev == nullptr && readyLists_[prio] != task) {
    return false;
  }
  if (next == nullptr && readyListsTail_[prio] != task) {
    return false;
  }

  if (prev != nullptr) {
    prev->next = next;
  } else {
    readyLists_[prio] = next;
  }

  if (next != nullptr) {
    next->prev = prev;
  } else {
    readyListsTail_[prio] = prev;
  }

  task->prev = nullptr;
  task->next = nullptr;

  if (readyLists_[prio] == nullptr) {
    clearBit(prio);
  }

  return true;
}

rtos::unsafe::TCB *rtos::unsafe::PriorityBitmap::getHighest() const {
  if (bitmap_ == 0U) {
    return nullptr;
  }

  const uint8_t highestPrio = static_cast<uint8_t>(__builtin_clz(bitmap_));
  return readyLists_[highestPrio];
}

bool rtos::unsafe::PriorityBitmap::isAlone() const {
  // this checks if there's more than 1 bit set
  if ((bitmap_ & (bitmap_ - 1)) != 0 && bitmap_ != 0) 
    return false;
  return getHighest() == nullptr;
}

void rtos::unsafe::PriorityBitmap::setBit(uint8_t priority) {
  bitmap_ |= (1UL << (31U - priority));
}

void rtos::unsafe::PriorityBitmap::clearBit(uint8_t priority) {
  bitmap_ &= ~(1UL << (31U - priority));
}