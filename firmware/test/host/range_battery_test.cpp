#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include "obstacles/RangeReadings.h"
#include "power/BatteryModel.h"

int main() {
  using ObstacleFeedback::noReading;
  ObstacleFeedback::RangeReadings<4> sensors;
  assert(sensors.nearest(0) == noReading);
  // Four independent channels: choose the nearest, not the last in the array.
  for (size_t i = 0; i < 4; ++i) sensors.started(i, 1000);
  sensors.measured(0, 1700, 1000);
  sensors.measured(1, 200, 1000);
  sensors.measured(2, 800, 1000);
  sensors.measured(3, 500, 1000);
  assert(sensors.nearest(1100) == 200);
  sensors.failed(1);
  assert(!sensors.online(1) && sensors.nearest(1100) == 500);
  sensors.measured(3, noReading, 1100);
  assert(sensors.nearest(1100) == 800);
  // Expiry is per channel, including the exact 300-ms boundary.
  sensors.measured(0, 1700, 1299);
  assert(sensors.nearest(1299) == 800);
  assert(sensors.nearest(1300) == 1700);
  assert(sensors.nearest(1599) == noReading);
  assert(sensors.stalled(2, 3000));
  // Invalid quality still means the sensor is delivering data: don't reset it.
  sensors.measured(2, noReading, 2999);
  assert(!sensors.stalled(2, 3000));
  sensors.started(1, 3000); // Recovered device may not reuse its old 200-mm reading.
  assert(sensors.reading(1, 3000) == noReading);
  sensors.measured(1, 100, 3001);
  assert(sensors.nearest(3001) == 100);
  // The ESP32 millis() counter wraps after ~49.7 days.
  const uint32_t beforeWrap = UINT32_MAX - 100;
  sensors.started(0, beforeWrap);
  sensors.measured(0, 80, beforeWrap);
  assert(sensors.reading(0, 50) == 80);
  assert(sensors.reading(0, 200) == noReading);
  assert(!sensors.stalled(0, 50));
  assert(sensors.stalled(0, 2000));

  const auto full = BatteryMonitor::fromAdcMillivolts(2100, 2, 1);
  assert(full.valid && std::abs(full.voltage - 4.2f) < 0.0001f && full.percent == 100);
  const float voltage[] = {3.3f, 3.5f, 3.6f, 3.7f, 3.8f, 4.f, 4.2f};
  const int percent[] = {0, 8, 15, 30, 45, 80, 100};
  for (size_t i = 0; i < 7; ++i)
    assert(BatteryMonitor::voltageToPercent(voltage[i]) == percent[i]);
  assert(BatteryMonitor::voltageToPercent(3.9f) == 63);
  assert(!BatteryMonitor::fromAdcMillivolts(0, 2, 1).valid);
  assert(!BatteryMonitor::fromAdcMillivolts(2500, 2, 1).valid); // 5V is not a cell reading.
  assert(!BatteryMonitor::fromAdcMillivolts(std::numeric_limits<float>::quiet_NaN(), 2, 1).valid);
  const auto corrected = BatteryMonitor::fromAdcMillivolts(2000, 2, 1.05f);
  assert(corrected.valid && std::abs(corrected.voltage - 4.2f) < 0.0001f);
  std::cout << "Four-channel freshness/failure/recovery/wrap and battery conversion checks passed\n";
}
