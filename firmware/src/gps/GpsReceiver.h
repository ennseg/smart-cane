#pragma once
#include <stdint.h>
namespace GpsReceiver {
struct Position {
  bool fix = false;
  double lat = 0;
  double lon = 0;
  int sats = -1;
  double hdop = -1;
  uint32_t ts = 0;  // UTC from NMEA, absent until GPS supplies a credible date/time.
};
bool begin();
Position snapshot();
}
