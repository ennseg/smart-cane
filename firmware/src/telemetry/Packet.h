#pragma once
#include <ArduinoJson.h>
#include <cmath>
#include <cstring>
#include "gps/GpsReceiver.h"
#include "power/BatteryModel.h"

namespace TelemetryProtocol {
struct Reply {
  uint32_t periodSeconds = 0;
  bool locateNow = false;
};

inline void fillPacket(JsonDocument& doc, const char* device, uint32_t seq,
                       const char* type, const GpsReceiver::Position& gps,
                       bool buffered, int rssi,
                       const BatteryMonitor::Reading& battery = BatteryMonitor::Reading{}) {
  const bool valid = gps.fix && std::isfinite(gps.lat) && std::isfinite(gps.lon) &&
                     gps.lat >= -90 && gps.lat <= 90 && gps.lon >= -180 && gps.lon <= 180 &&
                     !(gps.lat == 0 && gps.lon == 0);
  doc["dev"] = device;
  doc["seq"] = seq;
  doc["type"] = type;
  doc["fix"] = valid;
  doc["net"] = "wifi";
  doc["buffered"] = buffered;
  if (gps.ts >= 1704067200UL) doc["ts"] = gps.ts;
  if (valid) {
    doc["lat"] = gps.lat;
    doc["lon"] = gps.lon;
  }
  if (gps.sats >= 0 && gps.sats <= 64) doc["sats"] = gps.sats;
  if (std::isfinite(gps.hdop) && gps.hdop >= 0 && gps.hdop <= 99.9) doc["hdop"] = gps.hdop;
  if (rssi >= -150 && rssi <= 0) doc["rssi"] = rssi;
  if (battery.valid && std::isfinite(battery.voltage) &&
      battery.voltage >= 2.5f && battery.voltage <= 4.35f &&
      battery.percent >= 0 && battery.percent <= 100) {
    doc["bat_v"] = battery.voltage;
    doc["bat_pct"] = battery.percent;
  }
}

inline bool parseReply(const char* body, size_t length, uint32_t expectedSeq, Reply& reply) {
  JsonDocument doc;
  if (deserializeJson(doc, body, length)) return false;
  if (!doc["ack"].is<uint32_t>() || doc["ack"].as<uint32_t>() != expectedSeq) return false;
  const char* command = doc["cmd"] | "";
  reply.locateNow = std::strcmp(command, "locate_now") == 0;
  const uint32_t period = doc["cfg"]["period_s"] | uint32_t(0);
  reply.periodSeconds = period >= 1 && period <= 86400 ? period : 0;
  return true;
}
}
