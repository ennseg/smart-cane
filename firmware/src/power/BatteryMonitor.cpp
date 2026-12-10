#include "BatteryMonitor.h"
#include "BoardConfig.h"
#include <Arduino.h>

namespace BatteryMonitor {
namespace {
constexpr uint32_t samplePeriodMs = 100;
constexpr uint32_t averagePeriodMs = 10000;
constexpr uint32_t maxAgeMs = 20000;
portMUX_TYPE mutex = portMUX_INITIALIZER_UNLOCKED;
Reading latest;
uint32_t measuredAt = 0;
#if CANE_BATTERY_ENABLED
uint32_t windowStartedAt = 0;
uint32_t lastSampleAt = 0;
uint32_t sumMillivolts = 0;
uint16_t sampleCount = 0;
#endif
}

void begin() {
#if CANE_BATTERY_ENABLED
  pinMode(BoardConfig::batteryPin, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(BoardConfig::batteryPin, ADC_11db);
  windowStartedAt = lastSampleAt = millis();
  Serial.println("Battery: D35, делитель 100к/100к; первое среднее через 10 с");
#else
  Serial.println("Battery: выключено; включи CANE_BATTERY_ENABLED после подключения делителя к D35");
#endif
}

void poll(uint32_t now) {
#if CANE_BATTERY_ENABLED
  if (uint32_t(now - lastSampleAt) < samplePeriodMs) return;
  lastSampleAt = now;
  sumMillivolts += analogReadMilliVolts(BoardConfig::batteryPin);
  ++sampleCount;
  if (uint32_t(now - windowStartedAt) < averagePeriodMs) return;
  const Reading reading = fromAdcMillivolts(float(sumMillivolts) / sampleCount,
      BoardConfig::batteryDividerRatio, BoardConfig::batteryCalibration);
  portENTER_CRITICAL(&mutex);
  latest = reading;
  measuredAt = now;
  portEXIT_CRITICAL(&mutex);
  if (reading.valid) Serial.printf("Battery: %.3f V, примерно %d %%\n", reading.voltage, reading.percent);
  else Serial.println("Battery: нет достоверного напряжения; проверь делитель и питание");
  sumMillivolts = 0;
  sampleCount = 0;
  windowStartedAt = now;
#else
  (void)now;
#endif
}

Reading snapshot() {
  portENTER_CRITICAL(&mutex);
  const Reading reading = latest;
  const uint32_t age = uint32_t(millis() - measuredAt);
  portEXIT_CRITICAL(&mutex);
  return age < maxAgeMs ? reading : Reading{};
}
}
