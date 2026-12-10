#pragma once
#include "FakeRangeBus.h"
class TwoWire {
 public:
  bool begin(int = 21, int = 22, unsigned = 100000) { return true; }
  void setTimeOut(unsigned) {}
  void beginTransmission(uint8_t value) { address = value; reg = 0; }
  void write(uint8_t value) { reg = uint16_t((reg << 8) | value); }
  uint8_t endTransmission(bool = true) { return FakeRangeBus::at(address) ? 0 : 2; }
  uint8_t requestFrom(uint8_t value, uint8_t count) {
    const auto* d = FakeRangeBus::at(value);
    if (!d) return 0;
    response = reg == 0xC0 ? (d->l1 ? 0 : 0xEE) : (d->l1 ? 0xEACC : 0);
    remaining = count;
    return count;
  }
  int read() { return (response >> (8 * --remaining)) & 0xFF; }
 private:
  uint8_t address = 0;
  uint16_t reg = 0;
  uint16_t response = 0;
  uint8_t remaining = 0;
};
extern TwoWire Wire;
