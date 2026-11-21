#pragma once
#include "../memory/MemPool.h"
#include <cstdint>

class Task {
public:
  virtual void init() = 0;
  virtual void Routine() = 0;
  virtual void end() = 0;

protected:
  void *alloc();
  void free(void *ptr);

private:
    MemPool memPool;
};

class CriticalSection
{
  private: 
    static inline uint32_t _critical_id_counter = 0U;
    static inline int _critical_depth = 0;
    static inline uint32_t _saved_primask = 0U;

    static inline uint32_t read_and_disable_irq() 
    {
        uint32_t primask;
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
        __asm volatile (
            "msr primask, %0\n"
            :
            : "r" (primask)
            : "memory"
        );
    }
  public:
    CriticalSection()
     : _critical_id_counter(0), _critical_depth(0), _saved_primask(0U)
    {
    }

    static uint32_t enterCritical(void);
    static void exitCritical(uint32_t id);
};