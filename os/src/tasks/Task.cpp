#include "../../include/rtos/tasks.h"
#include "../arch/systemConstants.h"

extern "C" void task_trampoline(void* task_ptr) {
  auto* task = static_cast<rtos::Task*>(task_ptr);

  task->init();
  task->Routine();
  task->end();

  rtos::task_manager.onTaskFinished(*task);
}

extern "C" void rtos_start_systick_raw(uint32_t reload_ticks) 
{
  constexpr uint32_t SCB_SHPR3_ADDR = 0xE000ED20UL;
  constexpr uint32_t SYST_CSR_ADDR   = 0xE000E010UL;
  constexpr uint32_t SYST_RVR_ADDR   = 0xE000E014UL;
  constexpr uint32_t SYST_CVR_ADDR   = 0xE000E018UL;

  auto &shpr3 = *reinterpret_cast<volatile uint32_t *>(SCB_SHPR3_ADDR);

  shpr3 = (shpr3 & ~0xFFFF0000UL) | (0xFFUL << 16) | (0xE0UL << 24);

  auto &rvr = *reinterpret_cast<volatile uint32_t *>(SYST_RVR_ADDR);
  auto &cvr = *reinterpret_cast<volatile uint32_t *>(SYST_CVR_ADDR);
  auto &csr = *reinterpret_cast<volatile uint32_t *>(SYST_CSR_ADDR);

  // reject 0 (underflow), 1 (rvr = 0 disables reload), and values over 24-bit max (wrap)
  if (reload_ticks < 2U || reload_ticks > 0x01000000UL)
    return;

  rvr = (reload_ticks - 1U) & 0x00FFFFFFUL;
  cvr = 0U;
  csr = (1U << 0) | (1U << 1) | (1U << 2); // ENABLE | TICKINT | CLKSOURCE (CPU clock)
}

rtos::Task::Task(void *storage, uint32_t *stack_buf, std::size_t stack_words,
           uint8_t priority)
    : tcb_{
          .stackPointer = nullptr,
          .stackBase = stack_buf,
          .stackWords = stack_words,
          .priority = priority,
          .wakeTick = 0,
          .state = rtos::unsafe::TaskState::Dormant,
          .next = nullptr,
          .prev = nullptr
      } {
  if (storage != nullptr) {
    memPool_.init(storage, TASK_MEMPOOL_BLOCK_SIZE, TASK_MEMPOOL_BLOCK_COUNT);
  }
}

void rtos::Task::initStack() 
{
  if (tcb_.stackBase == nullptr || tcb_.stackWords < 18) {
    tcb_.stackPointer = nullptr;
    return;
  }

  uintptr_t top = reinterpret_cast<uintptr_t>(tcb_.stackBase + tcb_.stackWords);
  top &= ~uintptr_t{7};
  uint32_t* sp = reinterpret_cast<uint32_t*>(top);

  *(--sp) = 0x01000000U;
  *(--sp) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&task_trampoline));
  *(--sp) = 0U;
  *(--sp) = 0U;
  *(--sp) = 0U;
  *(--sp) = 0U;
  *(--sp) = 0U;
  *(--sp) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(this));

  for (int i = 0; i < 8; ++i) 
  {
    *(--sp) = 0U;
  }

  tcb_.stackPointer = sp;
}

void *rtos::Task::alloc() { return memPool_.allocate(); }

void rtos::Task::free(void *ptr) { memPool_.free(ptr); }

void rtos::Task::yield() {
  rtos::TaskManager::triggerContextSwitch();
}

void rtos::Task::sleep(uint32_t ticks) {
  rtos::task_manager.sleepCurrent(ticks);
}

bool rtos::Task::setPriority(uint8_t prio)
{
  return rtos::task_manager.setPriority(*this, prio);
}
