#pragma once
#include <cstddef>
#include <cstdint>

#ifndef RTOS_MAX_TIMERS
#define RTOS_MAX_TIMERS 16
#endif

extern "C" void rtos_check_timers();

namespace rtos {

using TimerCallback = void (*)(void *arg);

namespace unsafe {
class SoftwareTimer {
public:
  SoftwareTimer() = default;

  void start(uint32_t currentTick, uint32_t period, bool periodic,
             TimerCallback cb, void *arg = nullptr) {
    periodTicks_ = period;
    expirationTick_ = currentTick + period;
    autoReload_ = periodic;
    callback_ = cb;
    arg_ = arg;
    active_ = true;
  }

  void stop() {
    active_ = false;
    callback_ = nullptr;
    arg_ = nullptr;
  }

  void checkAndUpdate(uint32_t currentTick) {
    if (!active_) {
      return;
    }

    if (static_cast<int32_t>(currentTick - expirationTick_) >= 0) {
      // Save callback and arg locally in case the callback restarts/stops this timer
      TimerCallback cb = callback_;
      void *arg = arg_;

      if (autoReload_) {
        expirationTick_ += periodTicks_;
      } else {
        active_ = false;
      }

      if (cb != nullptr) {
        cb(arg);
      }
    }
  }

  bool isActive() const { return active_; }
  uint32_t getExpirationTick() const { return expirationTick_; }
  bool isAutoReload() const { return autoReload_; }

private:
  uint32_t expirationTick_ = 0;
  uint32_t periodTicks_ = 0;
  bool autoReload_ = false;
  bool active_ = false;
  TimerCallback callback_ = nullptr;
  void *arg_ = nullptr;
};

inline volatile uint32_t gTickCount = 0;
} // namespace unsafe

using TimerHandle = std::size_t;

template <std::size_t MaxTimers> class TimerManager {
public:
  static constexpr TimerHandle kInvalidHandle = static_cast<TimerHandle>(-1);

  TimerHandle startTimer(uint32_t period, bool autoReload, TimerCallback cb,
                         void *arg = nullptr) {
    return startTimer(period, autoReload, cb, arg, unsafe::gTickCount);
  }

  TimerHandle startTimer(uint32_t period, bool autoReload, TimerCallback cb,
                         void *arg, uint32_t currentTick) {
    for (std::size_t i = 0; i < MaxTimers; ++i) {
      if (!timers_[i].isActive()) {
        timers_[i].start(currentTick, period, autoReload, cb, arg);
        return i;
      }
    }
    return kInvalidHandle;
  }

  void stopTimer(TimerHandle handle) {
    if (handle < MaxTimers) {
      timers_[handle].stop();
    }
  }

private:
  unsafe::SoftwareTimer timers_[MaxTimers];

  void checkTimers(uint32_t currentTick) {
    for (auto &timer : timers_) {
      if (timer.isActive()) {
        timer.checkAndUpdate(currentTick);
      }
    }
  }

  friend void ::rtos_check_timers();
};

inline rtos::TimerManager<RTOS_MAX_TIMERS> timer_manager;

} // namespace rtos