#pragma once
#include "Wire.h"
constexpr int VL53L0X_ERROR_NONE = 0;
class Adafruit_VL53L0X {
 public:
  enum { VL53L0X_SENSE_LONG_RANGE };
  int Status = 0;
  bool begin(uint8_t newAddress, bool, TwoWire*, int) {
    auto* d = FakeRangeBus::at(0x29);
    if (!d || !d->initOk || d->l1) return false;
    d->address = address = newAddress;
    FakeRangeBus::addressAssignments.push_back(newAddress);
    return true;
  }
  bool startRangeContinuous(int) { return FakeRangeBus::at(address) != nullptr; }
  bool isRangeComplete() { Status = FakeRangeBus::at(address) ? 0 : 1; return true; }
  uint16_t readRangeResult() { const auto* d = FakeRangeBus::at(address); Status = d ? 0 : 1; return d ? d->millimetres : 0; }
  uint8_t readRangeStatus() { return 0; }
 private:
  uint8_t address = 0x29;
};
