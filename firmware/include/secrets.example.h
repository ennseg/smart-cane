#pragma once

#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define CANE_DEVICE_ID "YOUR_DEVICE_ID"
#define CANE_SERVER_URL "https://193.124.225.100:8443/api/v1/telemetry"
#define CANE_TOKEN "YOUR_DEVICE_TOKEN"
#define CANE_HMAC_SECRET "YOUR_HMAC_SECRET"

// Default for NEO-M8N / NEO-6M; change if the receiver was reconfigured.
#define CANE_GPS_BAUD 9600

// Set to 1 only after the 100k/100k divider is wired to D35.
#ifndef CANE_BATTERY_ENABLED
#define CANE_BATTERY_ENABLED 1
#endif
// Optional correction after comparison with a voltmeter: actual / reported.
#ifndef CANE_BATTERY_CALIBRATION
#define CANE_BATTERY_CALIBRATION 1.0f
#endif
