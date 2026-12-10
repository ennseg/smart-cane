#pragma once
#include <cstdint>
#include <vector>
namespace FakeRangeBus {
struct Device {
  bool present = true;
  bool powered = false;
  bool initOk = true;
  bool l1 = false;
  uint8_t address = 0x29;
  uint16_t millimetres = 700;
};
extern Device devices[4];
extern uint32_t now;
extern std::vector<unsigned> addressAssignments;
inline Device* at(uint8_t address) {
  Device* result = nullptr;
  for (auto& d : devices) {
    if (d.present && d.powered && d.address == address) {
      if (result) return nullptr; // Simulate an ambiguous I2C collision.
      result = &d;
    }
  }
  return result;
}
}
