#include "WifiConnection.h"

#include <Arduino.h>
#include <WiFi.h>
#include "secrets.h"

namespace WifiConnection {
void begin() {
  WiFi.persistent(false);
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) {
    Serial.printf("Wi-Fi disconnected: reason=%u\n", unsigned(info.wifi_sta_disconnected.reason));
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("Connecting to Wi-Fi...");
}

bool connected() {
  return WiFi.status() == WL_CONNECTED;
}

void printConnectionInfo() {
  Serial.println("Wi-Fi connected");
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());
}
}  // namespace WifiConnection
