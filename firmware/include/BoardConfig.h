#pragma once
#include <cstddef>
#include <cstdint>
#include "secrets.h"
#ifndef CANE_GPS_BAUD
#define CANE_GPS_BAUD 9600
#endif
#ifndef CANE_BATTERY_ENABLED
#define CANE_BATTERY_ENABLED 0
#endif
#ifndef CANE_BATTERY_CALIBRATION
#define CANE_BATTERY_CALIBRATION 1.0f
#endif
namespace BoardConfig {
constexpr int gpsRx = 16;  // GPS TX -> ESP32 RX2.
constexpr int gpsTx = 17;  // GPS RX <- ESP32 TX2.
constexpr int rangeSda = 21;
constexpr int rangeScl = 22;
constexpr int rangeShutdownPins[] = {18, 19, 25, 26};
constexpr uint8_t rangeAddresses[] = {0x30, 0x31, 0x32, 0x33};
constexpr size_t rangeCount = sizeof(rangeShutdownPins) / sizeof(rangeShutdownPins[0]);
static_assert(rangeCount == sizeof(rangeAddresses) / sizeof(rangeAddresses[0]), "Range pin/address count mismatch");
constexpr int rangeShutdown = rangeShutdownPins[0]; // Legacy single-sensor source, not started.
constexpr int batteryPin = 35; // ADC1: available while Wi-Fi is active.
constexpr float batteryDividerRatio = 2.0f; // 100 kOhm / 100 kOhm.
constexpr float batteryCalibration = CANE_BATTERY_CALIBRATION;
static_assert(batteryCalibration > 0.0f, "Battery calibration must be positive");
constexpr unsigned long gpsBaud = CANE_GPS_BAUD;
constexpr unsigned long gpsMaxAgeMs = 5000;
}
