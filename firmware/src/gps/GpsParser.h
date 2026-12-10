#pragma once
#include <TinyGPSPlus.h>
#include <algorithm>
#include <ctime>
#include "GpsReceiver.h"

namespace GpsReceiver {
// Called only by the GPS task. The process timezone is initialized to UTC in begin().
inline Position decodePosition(TinyGPSPlus& parser, unsigned long maxAgeMs) {
  Position position;
  position.fix = parser.location.isValid() && parser.location.age() <= maxAgeMs;
  if (position.fix) {
    position.lat = parser.location.lat();
    position.lon = parser.location.lng();
    position.fix = !(position.lat == 0 && position.lon == 0);
  }
  if (parser.satellites.isValid() && parser.satellites.age() <= 10000) {
    position.sats = std::min(int(parser.satellites.value()), 64);
  }
  if (parser.hdop.isValid() && parser.hdop.age() <= 10000) {
    position.hdop = std::min(parser.hdop.hdop(), 99.9);
  }
  if (parser.date.isValid() && parser.time.isValid() && parser.date.age() <= 2000 &&
      parser.time.age() <= 2000 && parser.date.year() >= 2024 && parser.date.year() <= 2099) {
    std::tm utc{};
    utc.tm_year = parser.date.year() - 1900;
    utc.tm_mon = parser.date.month() - 1;
    utc.tm_mday = parser.date.day();
    utc.tm_hour = parser.time.hour();
    utc.tm_min = parser.time.minute();
    utc.tm_sec = parser.time.second();
    const std::time_t epoch = std::mktime(&utc);
    if (epoch >= 1704067200) position.ts = uint32_t(epoch) + parser.time.age() / 1000;
  }
  return position;
}
}
