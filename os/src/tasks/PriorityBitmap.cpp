#include "../../include/rtos/tasks.h"

void rtos::unsafe::PriorityBitmap::init() {
  bitmap_ = 0;
  for (auto &list : readyLists_) {
    list = nullptr;
  }
}

bool rtos::unsafe::PriorityBitmap::insertReady(rtos::unsafe::TCB *task) {
  if (task == nullptr || task->priority >= PRIORITY_COUNT) {
    return false;
  }
  // Already linked in readyLists_[priority] (or guard against stale pointers)
  if (task->state == rtos::unsafe::TaskState::Ready &&
      (task->prev != nullptr || task->next != nullptr || readyLists_[task->priority] == task)) {
    return true;
  }

  rtos::unsafe::TCB *curr = readyLists_[task->priority];

  task->prev = nullptr;
  task->next = curr;
  if (curr != nullptr) {
    curr->prev = task;
  }

  readyLists_[task->priority] = task;
  task->state = rtos::unsafe::TaskState::Ready;
  setBit(task->priority);

  return true;
}

bool rtos::unsafe::PriorityBitmap::removeReady(rtos::unsafe::TCB *task) {
  if (task == nullptr || task->priority >= PRIORITY_COUNT) {
    return false;
  }

  rtos::unsafe::TCB *prev = task->prev;
  rtos::unsafe::TCB *next = task->next;

  if (prev != nullptr) 
  {
    prev->next = next;
  } 
  else 
  {
    if (readyLists_[task->priority] != task && next == nullptr) 
    {
      return false;
    }
    readyLists_[task->priority] = next;
  }

  if (next != nullptr) {
    next->prev = prev;
  }

  task->prev = nullptr;
  task->next = nullptr;

  if (readyLists_[task->priority] == nullptr) 
  {
    clearBit(task->priority);
  }

  return true;
}

bool rtos::unsafe::PriorityBitmap::removeReady(rtos::unsafe::TCB *task) 
{
  if (task == nullptr || task->priority >= PRIORITY_COUNT)
    return false;

  rtos::unsafe::TCB *prev = task->prev;
  rtos::unsafe::TCB *next = task->next;

  if (prev != nullptr)
    prev->next = next;
  else
    readyLists_[task->priority] = next;

  if (next != nullptr)
    next->prev = prev;

  task->prev = nullptr;
  task->next = nullptr;

  if (readyLists_[task->priority] == nullptr)
    clearBit(task->priority);

  return true;
}

rtos::unsafe::TCB* rtos::unsafe::PriorityBitmap::getHighest()
{
  if (bitmap_ == 0U) {
    return nullptr;
  }

  const uint8_t highestPrio = static_cast<uint8_t>(__builtin_clz(bitmap_));
  return readyLists_[highestPrio];
}

void rtos::unsafe::PriorityBitmap::setBit(uint8_t priority) {bitmap_ |= (1UL << (31U - priority));}

void rtos::unsafe::PriorityBitmap::clearBit(uint8_t priority) {bitmap_ &= ~(1UL << (31U - priority));}