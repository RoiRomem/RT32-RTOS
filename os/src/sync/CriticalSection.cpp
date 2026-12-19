#include "../../include/rtos/sync.h"

uint32_t rtos::unsafe::CriticalSection::read_and_disable_irq() {
  uint32_t primask;
  /*
  clones the state data to primask
  and disabales interrupts
  */
  __asm volatile("mrs %0, primask\n"
                 "cpsid i\n"
                 : "=r"(primask)
                 :
                 : "memory");
  return primask;
}

void rtos::unsafe::CriticalSection::write_primask(uint32_t primask) {
  /*
  restores saved PRIMASK state:
  0 re-enables interrupts, 1 keeps them masked.
  */
  __asm volatile("msr primask, %0\n" : : "r"(primask) : "memory");
}

rtos::unsafe::CriticalSectionId rtos::unsafe::CriticalSection::enterCritical() {
  uint32_t prev = read_and_disable_irq();
  uint32_t id = ++_critical_id_counter;

  if (_critical_depth == 0) {
    _saved_primask = prev;
  }
  _critical_depth++;

  return id;
}

void rtos::unsafe::CriticalSection::exitCritical(CriticalSectionId id) {
  (void)id;

  if (_critical_depth <= 0) {
    return;
  }

  _critical_depth--;

  if (_critical_depth == 0) {
    write_primask(_saved_primask);
  }
}