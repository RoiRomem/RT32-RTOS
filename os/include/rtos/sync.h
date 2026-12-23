/* This is a synchronization header for the rtos. it connects user code into the
 * rtos */
#pragma once
#include <cstdint>

namespace rtos {
namespace unsafe {
typedef uint32_t CriticalSectionId;

// critical sections shouldn't be used as a standalone unless you have a good reason to do so. Use CriticalGuard instead for stack based RAII critical sections.
class CriticalSection {
private:
  static inline uint32_t _critical_id_counter = 0U;
  static inline int _critical_depth = 0;
  static inline uint32_t _saved_primask = 0U;

  static uint32_t read_and_disable_irq();
  static void write_primask(uint32_t primask);

public:
    static CriticalSectionId enterCritical();
    static void exitCritical(CriticalSectionId id);
};
}; // namespace unsafe

class CriticalGuard {
private:
    unsafe::CriticalSectionId id_;
public:
    CriticalGuard();
    ~CriticalGuard();
};
}; // namespace rtos