#include "SingleRangeMonitor.h"
#include "VibrationMotor.h"
#include <Adafruit_VL53L0X.h>
#include <Arduino.h>
#include <VL53L1X.h>
#include <Wire.h>
#include "BoardConfig.h"

namespace SingleRangeMonitor {
namespace {
constexpr uint8_t address = 0x29;
constexpr uint16_t noReading = UINT16_MAX;
enum class Model { Unknown, L0X, L1X };
Model model = Model::Unknown;
Adafruit_VL53L0X l0;
VL53L1X l1;

int readId(uint16_t reg, bool wide, uint8_t count) {
  Wire.beginTransmission(address);
  if (wide) Wire.write(uint8_t(reg >> 8));
  Wire.write(uint8_t(reg));
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom(address, count) != count) return -1;
  int value = 0;
  while (count--) value = (value << 8) | Wire.read();
  return value;
}

bool startSensor() {
  model = Model::Unknown;
  digitalWrite(BoardConfig::rangeShutdown, LOW);
  pinMode(BoardConfig::rangeShutdown, OUTPUT_OPEN_DRAIN);
  delay(10);
  digitalWrite(BoardConfig::rangeShutdown, HIGH);
  delay(100);
  const int id0 = readId(0xC0, false, 1);
  if (id0 == 0xEE) {
    Serial.println("Range: detected VL53L0X (0xEE)");
    if (!l0.begin(address, false, &Wire, Adafruit_VL53L0X::VL53L0X_SENSE_LONG_RANGE) ||
        !l0.startRangeContinuous(80)) return false;
    model = Model::L0X;
    return true;
  }
  const int id1 = readId(0x010F, true, 2);
  if (id1 == 0xEACC) {
    Serial.println("Range: detected VL53L1X-compatible chip (0xEACC)");
    l1.setBus(&Wire);
    l1.setTimeout(100);
    if (!l1.init() || !l1.setDistanceMode(VL53L1X::Long) ||
        !l1.setMeasurementTimingBudget(50000)) return false;
    l1.startContinuous(80);
    if (l1.last_status != 0) return false;
    model = Model::L1X;
    return true;
  }
  Serial.printf("Range: unknown/no chip, ID8=%d, ID16=%d. Check VIN/GND/SDA/SCL/X.\n",
                id0, id1);
  return false;
}

bool readSample(bool& ready, uint16_t& distance) {
  ready = false;
  if (model == Model::L0X) {
    ready = l0.isRangeComplete();
    if (l0.Status != VL53L0X_ERROR_NONE) return false;
    if (ready) {
      const uint16_t mm = l0.readRangeResult();
      const uint8_t status = l0.readRangeStatus();
      if (l0.Status != VL53L0X_ERROR_NONE) return false;
      distance = status == 0 ? mm : noReading;
    }
  } else {
    ready = l1.dataReady();
    if (l1.last_status != 0) return false;
    if (ready) {
      const uint16_t mm = l1.read(false);
      if (l1.last_status != 0 || l1.timeoutOccurred()) return false;
      const auto status = l1.ranging_data.range_status;
      const bool valid = status == VL53L1X::RangeValid ||
                         status == VL53L1X::RangeValidMinRangeClipped;
      distance = valid ? mm : noReading;
    }
  }
  return true;
}

void monitorSensor() {
  uint16_t distance = noReading;
  unsigned long lastSampleAt = millis();
  unsigned long lastLogAt = 0;
  for (;;) {
    bool ready;
    if (!readSample(ready, distance)) break;
    const unsigned long now = millis();
    if (ready) lastSampleAt = now;
    if (now - lastSampleAt > 300) distance = noReading;
    VibrationMotor::update(distance, now);
    if (now - lastLogAt >= 500) {
      if (distance == noReading) Serial.println("Range: нет достоверного измерения");
      else Serial.printf("Расстояние: %.1f см\n", distance / 10.0);
      lastLogAt = now;
    }
    if (now - lastSampleAt >= 2000) break;
    delay(10);
  }
  VibrationMotor::update(noReading, millis());
}

void run(void*) {
  if (!Wire.begin(BoardConfig::rangeSda, BoardConfig::rangeScl, 100000)) {
    Serial.println("Range: ошибка запуска I2C");
    vTaskDelete(nullptr);
    return;
  }
  Wire.setTimeOut(50);
  for (;;) {
    if (startSensor()) {
      Serial.println("Range: датчик готов, вибрация включена");
      monitorSensor();
    }
    VibrationMotor::update(noReading, millis());
    Serial.println("Range: повтор подключения через 2 с");
    delay(2000);
  }
}
}

void begin() {
  VibrationMotor::begin();
  if (xTaskCreate(run, "range-monitor", 8192, nullptr, 1, nullptr) != pdPASS) {
    Serial.println("Range: ошибка запуска задачи");
  }
}
}
