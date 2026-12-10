#pragma once
#include "Wire.h"
class VL53L1X {
 public:
  enum { Long, RangeValid, RangeValidMinRangeClipped };
  struct { int range_status = RangeValid; } ranging_data;
  uint8_t last_status = 0;
  void setBus(TwoWire*) {}
  void setTimeout(int) {}
  bool init() { const auto* d = FakeRangeBus::at(address); return d && d->initOk && d->l1; }
  void setAddress(uint8_t value) {
    auto* d = FakeRangeBus::at(address);
    last_status = d ? 0 : 1;
    if (d) { d->address = value; FakeRangeBus::addressAssignments.push_back(value); }
    address = value;
  }
  bool setDistanceMode(int) { return true; }
  bool setMeasurementTimingBudget(unsigned) { return true; }
  void startContinuous(int) { last_status = FakeRangeBus::at(address) ? 0 : 1; }
  bool dataReady() { last_status = FakeRangeBus::at(address) ? 0 : 1; return true; }
  uint16_t read(bool) { const auto* d = FakeRangeBus::at(address); last_status = d ? 0 : 1; return d ? d->millimetres : 0; }
  bool timeoutOccurred() { return false; }
 private:
  uint8_t address = 0x29;
};
