/* This is a synchronization header for the rtos. it connects user code into the
 * rtos */
#pragma once
#include <cstdint>
#include <type_traits>

namespace rtos {
namespace unsafe {
struct TCB;

typedef uint32_t CriticalSectionId;

// critical sections shouldn't be used as a standalone unless you have a good
// reason to do so. Use CriticalGuard instead for stack based RAII critical
// sections.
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

class EventGroup {
private:
  uint32_t bitmask_;
  unsafe::TCB *waitHead_;

public:
  void set(uint32_t mask);
  void setBit(bool value, uint8_t index);
  uint32_t waitBits(uint32_t mask, bool waitAll = true,
                    bool clearOnExit = false);
};

struct BinaryTag {};
struct CountingTag {};

class Semaphore {
private:
  uint32_t count_;
  uint32_t maxCount_;
  unsafe::TCB *waitHead_;

  void insertIntoWaitList(unsafe::TCB *tcb);
  static void onSemaphoreTimeout(void *arg);
  void removeFromWaitList(unsafe::TCB* tcb);

public:
  static constexpr BinaryTag binary{};
  static constexpr CountingTag counting{};

  constexpr Semaphore(BinaryTag, uint32_t initial = 0);
  constexpr Semaphore(CountingTag, uint32_t max_count, uint32_t initial = 0);

  bool wait();
  bool wait(uint32_t timeout_ticks);
  void signal();
};
}; // namespace rtos