#pragma once
#include <cstdint>

typedef uint32_t CriticalSectionId;
// a critical section implementation, this shouldn't be used unless you have a good reason to do so. Use CriticalGuard instead for stack based RAII critical sections.
class CriticalSection
{
  private: 
    static inline uint32_t _critical_id_counter = 0U;
    static inline int _critical_depth = 0;
    static inline uint32_t _saved_primask = 0U;

    static inline uint32_t read_and_disable_irq() 
    {
        uint32_t primask;
        /*
        clones the state data to primask
        and disabales interrupts
        */
        __asm volatile (
            "mrs %0, primask\n"
            "cpsid i\n"
            : "=r" (primask)
            :
            : "memory"
        );
        return primask;
    }

    static inline void write_primask(uint32_t primask) 
    {
        /*
        restores saved PRIMASK state:
        0 re-enables interrupts, 1 keeps them masked.
        */
        __asm volatile (
            "msr primask, %0\n"
            :
            : "r" (primask)
            : "memory"
        );
    }
  public:
    static CriticalSectionId enterCritical();
    static void exitCritical(CriticalSectionId id);
};

// a simple RAII guard for critical sections for, this is for stack only use
class CriticalGuard {
public:
    CriticalGuard() : id_(CriticalSection::enterCritical()) {}
    CriticalGuard(CriticalSectionId id) : id_(id) {}
    ~CriticalGuard() {
        CriticalSection::exitCritical(id_);
    }
private:
    CriticalSectionId id_;
};