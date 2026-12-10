#include <Arduino.h>

#include "gps/GpsReceiver.h"
#include "obstacles/ObstacleFeedback.h"
#include "power/BatteryMonitor.h"
#include "input/SosButton.h"
#include "network/WifiConnection.h"
#include "telemetry/Telemetry.h"

void setup() {
  Serial.begin(115200);
  delay(1000);
  SosButton::begin();
  Serial.println("Smart cane: final / GPS + 4 ToF + D35 battery + SOS + HTTPS");
  BatteryMonitor::begin();
  if (!GpsReceiver::begin()) Serial.println("GPS: РѕС€РёР±РєР° Р·Р°РїСѓСЃРєР° Р·Р°РґР°С‡Рё");
  ObstacleFeedback::begin();
  WifiConnection::begin();
  if (!Telemetry::begin()) {
    Serial.println("Storage error");
    while (true) {
      delay(1000);
    }
  }
}

void loop() {
  const unsigned long now = millis();
  if (SosButton::poll(now)) {
    Telemetry::sendSos();
  }
  BatteryMonitor::poll(millis());
  delay(10);
}
