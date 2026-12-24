#pragma once

#include <cstdint>

using TimerCallback = void (*)();

class SoftwareTimer {
public:
  SoftwareTimer() = default;

  void start(uint32_t currentTick, uint32_t period, bool periodic,
             TimerCallback cb) {
    periodTicks_ = period;
    expirationTick_ = currentTick + period;
    autoReload_ = periodic;
    callback_ = cb;
    active_ = true;
  }

  void stop() { active_ = false; }

  void checkAndUpdate(uint32_t currentTick) {
    if (!active_) {
      return;
    }

    if (static_cast<int32_t>(currentTick - expirationTick_) >= 0) {
      if (autoReload_) {
        expirationTick_ += periodTicks_;
      } else {
        active_ = false;
      }

      if (callback_ != nullptr) {
        callback_();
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
};