#include "GpsReceiver.h"
#include "GpsParser.h"
#include <cstdlib>
#include <ctime>
#include <Arduino.h>
#include <TinyGPSPlus.h>
#include "BoardConfig.h"

namespace GpsReceiver {
namespace {
TinyGPSPlus parser;
portMUX_TYPE positionMux = portMUX_INITIALIZER_UNLOCKED;
Position latest;
unsigned long lastFixAt = 0;

void publish() {
  const Position current = decodePosition(parser, BoardConfig::gpsMaxAgeMs);
  const unsigned long measuredAt = current.fix ? millis() - parser.location.age() : 0;
  portENTER_CRITICAL(&positionMux);
  latest = current;
  lastFixAt = measuredAt;
  portEXIT_CRITICAL(&positionMux);
}

void run(void*) {
  unsigned long lastLogAt = 0;
  unsigned long lastNmeaAt = 0;
  bool receivedNmea = false;
  const unsigned long speeds[] = {BoardConfig::gpsBaud, 38400, 115200, 57600, 19200, 9600};
  size_t speedIndex = 0;
  unsigned long bytesInWindow = 0;
  for (;;) {
    while (Serial2.available() > 0) {
      ++bytesInWindow;
      if (parser.encode(char(Serial2.read()))) {
        lastNmeaAt = millis();
        receivedNmea = true;
      }
    }
    publish();
    const unsigned long now = millis();
    if (now - lastLogAt >= 5000) {
      const Position current = snapshot();
      if (current.fix) {
        Serial.printf("GPS: %.6f, %.6f; sats=%d; HDOP=%.1f\n",
                      current.lat, current.lon, current.sats, current.hdop);
      } else if (!receivedNmea || now - lastNmeaAt > 5000) {
        if (bytesInWindow == 0) {
          Serial.println("GPS: no UART bytes; check GPS power, common GND and GPS TX -> D16");
        } else {
          speedIndex = (speedIndex + 1) % (sizeof(speeds) / sizeof(speeds[0]));
          Serial2.updateBaudRate(speeds[speedIndex]);
          Serial.printf("GPS: UART data without valid NMEA, trying %lu baud\n", speeds[speedIndex]);
        }
      } else {
        Serial.printf("GPS: нет свежего фикса; sats=%d. Антенну вынеси под открытое небо.\n",
                      current.sats);
      }
      bytesInWindow = 0;
      lastLogAt = now;
    }
    delay(10);
  }
}
}

bool begin() {
  setenv("TZ", "UTC0", 1);
  tzset();
  Serial2.setRxBufferSize(2048);
  Serial2.begin(BoardConfig::gpsBaud, SERIAL_8N1, BoardConfig::gpsRx, BoardConfig::gpsTx);
  Serial.printf("GPS: UART2 %lu baud, RX=D%d, TX=D%d\n",
                BoardConfig::gpsBaud, BoardConfig::gpsRx, BoardConfig::gpsTx);
  return xTaskCreate(run, "gps", 4096, nullptr, 1, nullptr) == pdPASS;
}

Position snapshot() {
  Position result;
  unsigned long measuredAt;
  portENTER_CRITICAL(&positionMux);
  result = latest;
  measuredAt = lastFixAt;
  portEXIT_CRITICAL(&positionMux);
  if (result.fix && millis() - measuredAt > BoardConfig::gpsMaxAgeMs) result.fix = false;
  return result;
}
}
