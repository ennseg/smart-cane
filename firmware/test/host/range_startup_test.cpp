#include <cassert>
#include <iostream>
#include "Arduino.h"
#include "Wire.h"
#include "BoardConfig.h"
#include "obstacles/VibrationMotor.h"

namespace FakeRangeBus {
Device devices[4];
uint32_t now = 0;
std::vector<unsigned> addressAssignments;
}
FakeSerial Serial;
TwoWire Wire;
unsigned long millis() { return FakeRangeBus::now; }
void delay(unsigned long ms) { FakeRangeBus::now += ms; }
void digitalWrite(int pin, int level) {
  for (size_t i = 0; i < BoardConfig::rangeCount; ++i) {
    if (pin == BoardConfig::rangeShutdownPins[i]) {
      auto& d = FakeRangeBus::devices[i];
      if (level == HIGH && !d.powered) d.address = 0x29;
      d.powered = level == HIGH;
    }
  }
}
namespace VibrationMotor {
void begin() {}
void update(uint16_t, unsigned long) {}
}

// Exercise the real startup / read / shutdown code, replacing only hardware APIs.
#include "obstacles/ObstacleFeedback.cpp"

int main() {
  using namespace ObstacleFeedback;
  using namespace FakeRangeBus;
  assert(BoardConfig::rangeCount == 4);
  assert(startAll());
  assert(addressAssignments == std::vector<unsigned>({0x30, 0x31, 0x32, 0x33}));
  for (size_t i = 0; i < 4; ++i) {
    assert(readings.online(i));
    assert(devices[i].address == BoardConfig::rangeAddresses[i]);
    devices[i].millimetres = 100 + i * 100;
    assert(refresh(i));
  }
  assert(readings.nearest(now) == 100);
  // One unplugged device must not prevent later devices from being addressed.
  devices[1].present = false;
  assert(startAll());
  assert(!readings.online(1) && !devices[1].powered);
  assert(readings.online(0) && readings.online(2) && readings.online(3));
  const auto old0 = devices[0].address;
  devices[1].present = true;
  assert(startSensor(1));
  assert(devices[0].address == old0 && readings.online(1));
  // A device found but failing initialization must be held in reset.
  devices[2].initOk = false;
  assert(startAll());
  assert(!readings.online(2) && !devices[2].powered);
  assert(readings.online(3));
  devices[2].initOk = true;
  assert(startSensor(2));
  // Mixed chip IDs and L1 driver address reset after an XSHUT restart.
  devices[3].l1 = true;
  assert(startAll());
  assert(sensors[3].model == Model::L1X && devices[3].address == 0x33);
  park(3);
  assert(startSensor(3));
  assert(devices[3].address == 0x33 && refresh(3));
  // An unexpected device at 0x29 must not be readdressed as the missing channel.
  park(1);
  devices[0].address = 0x29;
  assert(!startSensor(1));
  assert(devices[0].address == 0x29 && !devices[1].powered);
  assert(startAll());
  assert(readings.online(0) && readings.online(1));
  std::cout << "Actual four-sensor startup: unique addresses, missing/failing chip isolation, mixed IDs and collision recovery passed\n";
}
