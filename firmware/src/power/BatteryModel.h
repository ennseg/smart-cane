#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace BatteryMonitor {
struct Reading {
  bool valid = false;
  float voltage = 0;
  int percent = -1;
  Reading() = default;
  Reading(bool isValid, float volts, int percentage)
      : valid(isValid), voltage(volts), percent(percentage) {}
};

// Approximate single-cell Li-ion curve from project architecture / simulator.
// Voltage under load is not an exact state-of-charge measurement.
inline int voltageToPercent(float voltage) {
  if (!std::isfinite(voltage)) return -1;
  constexpr float volts[] = {3.30f, 3.50f, 3.60f, 3.70f, 3.80f, 4.00f, 4.20f};
  constexpr int percent[] = {0, 8, 15, 30, 45, 80, 100};
  if (voltage <= volts[0]) return 0;
  for (size_t i = 1; i < sizeof(volts) / sizeof(volts[0]); ++i) {
    if (voltage <= volts[i]) {
      const float share = (voltage - volts[i - 1]) / (volts[i] - volts[i - 1]);
      return int(std::lround(percent[i - 1] + share * (percent[i] - percent[i - 1])));
    }
  }
  return 100;
}

inline Reading fromAdcMillivolts(float millivolts, float dividerRatio, float calibration) {
  const float voltage = millivolts * dividerRatio * calibration / 1000.0f;
  if (!std::isfinite(voltage) || voltage < 2.5f || voltage > 4.35f)
    return {};
  return {true, voltage, voltageToPercent(voltage)};
}
}
