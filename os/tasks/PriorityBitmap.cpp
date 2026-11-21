#include "PriorityBitmap.h"

void PriorityBitmap::init() {
  bitmap_ = 0;
  for (auto &list : readyLists_) {
    list = nullptr;
  }
}

// TODO: @itay
// these ones are empty implementations. they're itay's task, so he will
// implement them. I just added them to make the code compile.
bool PriorityBitmap::insertReady(
    TCB *task) { // you should insert the task at the head of the priority so
                 // it's stay O(1) instead of traversing the list. you can use
                 // the next pointer in the TCB to link the tasks together. :)
  return {};
}
bool PriorityBitmap::removeReady(
    TCB *task) { // remember the TCB is a doubly linked list, so you can remove
                 // the task in O(1) time. you can use the next and prev
                 // pointers in the TCB to unlink the task from the list. :)
  return {};
}

void PriorityBitmap::setBit(uint8_t priority) { bitmap_ |= (1 << priority); }

void PriorityBitmap::clearBit(uint8_t priority) { bitmap_ &= ~(1 << priority); }