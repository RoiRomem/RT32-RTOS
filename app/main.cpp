#include "../os/include/rtos.h"
#include <cstdint>

#define TEST_LIFECYCLE 1

/* .data check: confirms Reset_Handler copy_loop copied initialized globals from
 * Flash */
volatile uint32_t g_data_sentinel = 0x12345678U;

/* .bss checks: should start at 0 and both climb once the scheduler starts */
volatile uint32_t g_counter_a = 0;
volatile uint32_t g_counter_b = 0;
volatile uint32_t g_counter_oneshot = 0;
volatile uint32_t g_oneshot_init_ran = 0;
volatile uint32_t g_oneshot_end_ran = 0;

/* rough switch indicator (non-atomic, only for quick smoke-test inspection) */
volatile uint32_t g_last_task = 0;
volatile uint32_t g_switches = 0;

static constexpr uint8_t TEST_PRIORITY =
    10; /* higher priority than IDLE_PRIORITY (31) */

class CounterTask : public rtos::StaticTask<256> {
public:
  CounterTask(uint8_t priority, volatile uint32_t *counter, uint32_t id)
      : rtos::StaticTask<256>(priority), counter_(counter), id_(id) {}

  void Routine() override {
    while (true) {
      ++(*counter_);
      if (g_last_task != id_) {
        g_last_task = id_;
        ++g_switches;
      }

      for (volatile uint32_t i = 0; i < 10000U; ++i) {
      }
    }
  }

private:
  volatile uint32_t *counter_;
  uint32_t id_;
};

#if TEST_LIFECYCLE
class OneShotTask : public rtos::StaticTask<256> {
public:
  explicit OneShotTask(uint8_t priority) : rtos::StaticTask<256>(priority) {}

  void init() override { g_oneshot_init_ran = 1; }

  void Routine() override {
    for (uint32_t i = 0; i < 5U; ++i) {
      ++g_counter_oneshot;
      for (volatile uint32_t d = 0; d < 10000U; ++d) {
      }
    }
  }

  void end() override { g_oneshot_end_ran = 1; }
};

static OneShotTask task_oneshot(TEST_PRIORITY);
#endif

static CounterTask task_a(TEST_PRIORITY, &g_counter_a, 1);
static CounterTask task_b(TEST_PRIORITY, &g_counter_b, 2);

int rtos_app_main() {
  if (g_data_sentinel != 0x12345678U) {
    return -10; /* .data section copy failed */
  }

  if (g_counter_a != 0 || g_counter_b != 0) {
    return -11; /* .bss zeroing failed */
  }

  if (!rtos::task_manager.registerTask(task_a)) {
    return -1;
  }

  if (!rtos::task_manager.registerTask(task_b)) {
    return -2;
  }

#if TEST_LIFECYCLE
  if (!rtos::task_manager.registerTask(task_oneshot)) {
    return -3;
  }

  if (!rtos::task_manager.suspend(task_b)) {
    return -4;
  }
  if (!rtos::task_manager.resume(task_b)) {
    return -5;
  }
#endif

  return 0; /* kernel_boot() starts the scheduler after this returns 0 */
}