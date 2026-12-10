#pragma once
#include <cstddef>
#include <cstdint>

namespace ObstacleFeedback {
constexpr uint16_t noReading = UINT16_MAX;

// Every channel has its own freshness/watchdog; stale values never drive the motor.
template <size_t Count> class RangeReadings {
 public:
  static constexpr uint32_t maxAgeMs = 300;
  void started(size_t i, uint32_t now) {
    samples[i].online = true;
    samples[i].distance = noReading;
    samples[i].receivedAt = now;
  }
  void failed(size_t i) {
    samples[i].online = false;
    samples[i].distance = noReading;
  }
  void measured(size_t i, uint16_t millimetres, uint32_t now) {
    samples[i].distance = millimetres;
    samples[i].receivedAt = now; // Invalid results still prove that data arrives.
  }
  bool online(size_t i) const { return samples[i].online; }
  bool stalled(size_t i, uint32_t now) const {
    return samples[i].online && uint32_t(now - samples[i].receivedAt) >= 2000;
  }
  uint16_t reading(size_t i, uint32_t now) const {
    if (!samples[i].online || uint32_t(now - samples[i].receivedAt) >= maxAgeMs)
      return noReading;
    return samples[i].distance;
  }
  uint16_t nearest(uint32_t now) const {
    uint16_t result = noReading;
    for (size_t i = 0; i < Count; ++i) {
      const uint16_t mm = reading(i, now);
      if (mm < result) result = mm;
    }
    return result;
  }
 private:
  struct Sample {
    bool online = false;
    uint16_t distance = noReading;
    uint32_t receivedAt = 0;
  };
  Sample samples[Count];
};
}
