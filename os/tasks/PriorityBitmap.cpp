#include "PriorityBitmap.h"

void PriorityBitmap::init() {
  bitmap_ = 0;
  for (auto &list : readyLists_) {
    list = nullptr;
  }
}

bool PriorityBitmap::insertReady(
    TCB *task) 
    { 
       
      if (task == nullptr || task->priority >= PRIORITY_COUNT)
      {
        return false;
      }
      TCB* curr = readyLists_[task->priority];
      
      task->prev = nullptr;
      task->next = curr;
      if (curr != nullptr) 
        curr->prev = task;
      
      readyLists_[task->priority] = task;
      setBit(task->priority);

  return true;
}

bool PriorityBitmap::removeReady(TCB *task) 
{
  if (task == nullptr || task->priority >= PRIORITY_COUNT)
    return false;

  TCB *prev = task->prev;
  TCB *next = task->next;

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

TCB* PriorityBitmap::getHighest()
{
  if (bitmap_ == 0U) {
    return nullptr;
  }

  const uint8_t highestPrio = static_cast<uint8_t>(__builtin_clz(bitmap_));
  return readyLists_[highestPrio];
}

void PriorityBitmap::setBit(uint8_t priority) {bitmap_ |= (1UL << (31U - priority));}

void PriorityBitmap::clearBit(uint8_t priority) {bitmap_ &= ~(1UL << (31U - priority));}