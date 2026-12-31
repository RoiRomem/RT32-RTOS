#include "../../include/rtos/sync.h"

void rtos::EventGroup::set(uint32_t mask) {
    // this is itay's
    // this should be a critical section
}

void rtos::EventGroup::setBit(bool value, uint8_t index) {
  if (index >= 32) {
    return;
  }

  rtos::CriticalGuard guard;

  uint32_t mask = 1U << index;
  uint32_t newBitmask = value ? (bitmask_ | mask) : (bitmask_ & ~mask);

  set(newBitmask);
}

