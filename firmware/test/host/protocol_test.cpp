#include <cassert>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <limits>
#include <string>
#include "gps/GpsParser.h"
#include "telemetry/Packet.h"

unsigned long fakeNow = 1000;
unsigned long millis() { return fakeNow; }

void feed(TinyGPSPlus& parser, const std::string& payload) {
  unsigned checksum = 0;
  for (unsigned char ch : payload) checksum ^= ch;
  char suffix[8];
  std::snprintf(suffix, sizeof(suffix), "*%02X\r\n", checksum);
  for (char ch : "$" + payload + suffix) parser.encode(ch);
}

int main() {
#ifdef _WIN32
  _putenv_s("TZ", "UTC0");
#else
  setenv("TZ", "UTC0", 1);
#endif
  tzset();
  TinyGPSPlus parser;
  auto gps = GpsReceiver::decodePosition(parser, 5000);
  assert(!gps.fix && gps.sats == -1 && gps.ts == 0);

  feed(parser, "GNGGA,120000.00,5957.42930,N,03018.49728,E,1,08,1.2,10.0,M,0.0,M,,");
  feed(parser, "GNRMC,120000.00,A,5957.42930,N,03018.49728,E,0.0,0.0,281126,,,A");
  gps = GpsReceiver::decodePosition(parser, 5000);
  assert(gps.fix && gps.sats == 8);
  assert(std::abs(gps.lat - 59.957155) < 0.000001);
  assert(std::abs(gps.lon - 30.308288) < 0.000001);
  assert(std::abs(gps.hdop - 1.2) < 0.000001);
  assert(gps.ts > 1704067200UL);

  JsonDocument doc;
  TelemetryProtocol::fillPacket(doc, "test-cane", 1, "pos", gps, false, -61);
  assert(doc["fix"].as<bool>() && doc["lat"].is<double>());
  std::string json;
  serializeJson(doc, json);
  std::cout << json << '\n';

  // A pending SOS keeps the original position and GPS UTC even after the fix expires.
  const auto captured = gps;
  fakeNow += 6000;
  feed(parser, "GNRMC,120006.00,V,,,,,,,281126,,,N");
  gps = GpsReceiver::decodePosition(parser, 5000);
  assert(!gps.fix);
  doc.clear();
  TelemetryProtocol::fillPacket(doc, "test-cane", 2, "pos", gps, false, -61);
  assert(!doc["fix"].as<bool>() && doc["lat"].isNull() && doc["lon"].isNull());
  json.clear(); serializeJson(doc, json); std::cout << json << '\n';

  doc.clear();
  TelemetryProtocol::fillPacket(doc, "test-cane", 3, "sos", captured, true, -61);
  assert(doc["fix"].as<bool>() && doc["buffered"].as<bool>());
  json.clear(); serializeJson(doc, json); std::cout << json << '\n';

  // Optional battery fields use the real model and the existing server API.
  const auto battery = BatteryMonitor::fromAdcMillivolts(1900, 2, 1);
  doc.clear();
  TelemetryProtocol::fillPacket(doc, "test-cane", 4, "pos", gps, false, -61, battery);
  assert(doc["bat_pct"].as<int>() == 45);
  assert(std::abs(doc["bat_v"].as<float>() - 3.8f) < 0.0001f);
  json.clear(); serializeJson(doc, json); std::cout << json << '\n';
  doc.clear();
  TelemetryProtocol::fillPacket(doc, "test-cane", 5, "pos", gps, false, -61);
  assert(doc["bat_v"].isNull() && doc["bat_pct"].isNull());
  const BatteryMonitor::Reading corruptBattery{true, std::numeric_limits<float>::quiet_NaN(), 50};
  doc.clear();
  TelemetryProtocol::fillPacket(doc, "test-cane", 6, "pos", gps, false, -61, corruptBattery);
  assert(doc["bat_v"].isNull() && doc["bat_pct"].isNull());

  // Invalid numeric values must never escape as coordinates or NaN in JSON.
  gps.fix = true;
  gps.lat = std::numeric_limits<double>::quiet_NaN();
  doc.clear();
  TelemetryProtocol::fillPacket(doc, "test-cane", 4, "pos", gps, false, -200);
  assert(!doc["fix"].as<bool>() && doc["lat"].isNull() && doc["rssi"].isNull());

  TelemetryProtocol::Reply reply;
  const std::string valid = R"({"ack":3,"dup":false,"cmd":"locate_now","cfg":{"period_s":15}})";
  assert(TelemetryProtocol::parseReply(valid.c_str(), valid.size(), 3, reply));
  assert(reply.locateNow && reply.periodSeconds == 15);
  assert(!TelemetryProtocol::parseReply(valid.c_str(), valid.size(), 4, reply));
  assert(!TelemetryProtocol::parseReply("{}", 2, 0, reply));
  assert(!TelemetryProtocol::parseReply("broken", 6, 3, reply));
  const std::string invalidPeriod = R"({"ack":3,"cfg":{"period_s":-1}})";
  assert(TelemetryProtocol::parseReply(invalidPeriod.c_str(), invalidPeriod.size(), 3, reply));
  assert(!reply.locateNow && reply.periodSeconds == 0);
  std::cerr << "GPS parser, stale fix, SOS capture and protocol checks passed\n";
}
