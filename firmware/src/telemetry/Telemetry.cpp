#include "Telemetry.h"
#include "Packet.h"
#include <Arduino.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include "ServerTrust.h"

#include <freertos/queue.h>
#include <mbedtls/md.h>
#include <cstring>
#include "gps/GpsReceiver.h"
#include "network/WifiConnection.h"
#include "power/BatteryMonitor.h"
#include "secrets.h"

#ifndef CANE_INITIAL_SEQ
#define CANE_INITIAL_SEQ 0UL
#endif

namespace Telemetry {
namespace {
constexpr int httpTimeoutMs = 3000;
constexpr unsigned long locateWaitMs = 10000;
struct SosRequest {
  GpsReceiver::Position gps;
  BatteryMonitor::Reading battery;
  unsigned long queuedAt;
  bool offline;
};
struct Pending {
  String body;
  String signature;
  uint32_t seq = 0;
  bool sos = false;
  bool active = false;
};
Preferences preferences;
QueueHandle_t sosQueue = nullptr;
uint32_t periodMs = 30000;
bool locatePending = false;
unsigned long locateRequestedAt = 0;

String signBody(const String& body) {
  const auto* algorithm = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  if (algorithm == nullptr) return "";
  unsigned char digest[32];
  if (mbedtls_md_hmac(algorithm,
        reinterpret_cast<const unsigned char*>(CANE_HMAC_SECRET), strlen(CANE_HMAC_SECRET),
        reinterpret_cast<const unsigned char*>(body.c_str()), body.length(), digest) != 0) return "";
  char hex[65];
  for (size_t i = 0; i < sizeof(digest); ++i) {
    snprintf(hex + i * 2, 3, "%02x", unsigned(digest[i]));
  }
  return String(hex);
}

bool makePacket(Pending& pending, bool sos, const GpsReceiver::Position& gps, bool buffered,
                const BatteryMonitor::Reading& battery) {
  const uint32_t previous = max(preferences.getUInt("seq", 0), uint32_t(CANE_INITIAL_SEQ));
  if (previous == UINT32_MAX) {
    Serial.println("Telemetry: sequence exhausted; register a new device identity");
    return false;
  }
  const uint32_t seq = previous + 1;
  if (preferences.putUInt("seq", seq) == 0) {
    Serial.println("Telemetry: cannot save packet number");
    return false;
  }
  JsonDocument doc;
  TelemetryProtocol::fillPacket(doc, CANE_DEVICE_ID, seq, sos ? "sos" : "pos",
                                gps, buffered, WiFi.RSSI(), battery);
  pending.body = "";
  serializeJson(doc, pending.body);
  pending.signature = signBody(pending.body);
  pending.seq = seq;
  pending.sos = sos;
  pending.active = !pending.signature.isEmpty();
  return pending.active;
}

bool postPacket(const Pending& pending) {
  // TLS needs a wall clock to validate the server certificate after a cold start.
  if (time(nullptr) < 1704067200) {
    Serial.println("Telemetry: waiting for network time (SNTP)");
    return false;
  }
  WiFiClientSecure client;
  client.setCACert(serverCa);
  client.setHandshakeTimeout(8);
  HTTPClient http;
  http.setConnectTimeout(httpTimeoutMs);
  http.setTimeout(httpTimeoutMs);
  if (!http.begin(client, CANE_SERVER_URL)) {
    Serial.println("Telemetry: cannot open server URL (VPS requires https://)");
    return false;
  }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Device-Token", CANE_TOKEN);
  http.addHeader("X-Signature", pending.signature);
  Serial.printf("Sending [%s] packet: %lu\n", pending.sos ? "sos" : "pos",
                static_cast<unsigned long>(pending.seq));
  const int code = http.POST(pending.body);
  const String response = code > 0 ? http.getString() : HTTPClient::errorToString(code);
  http.end();
  Serial.printf("HTTP result: %d\n", code);
  Serial.println(response);
  if (code != 200) return false;
  TelemetryProtocol::Reply reply;
  if (!TelemetryProtocol::parseReply(response.c_str(), response.length(), pending.seq, reply)) {
    Serial.println("Telemetry: invalid acknowledgement; packet will be retried");
    return false;
  }
  if (reply.periodSeconds != 0) periodMs = reply.periodSeconds * 1000UL;
  if (reply.locateNow && !locatePending) {
    locatePending = true;
    locateRequestedAt = millis();
    Serial.println("Telemetry: /where requested a fresh position");
  }
  return true;
}

void run(void*) {
  Pending pending;
  unsigned long lastPositionAt = 0;
  unsigned long lastAttemptAt = 0;
  unsigned long retryMs = 0;
  unsigned attempts = 0;
  bool firstPosition = true;
  bool wasConnected = false;
  for (;;) {
    const unsigned long now = millis();
    const bool connected = WifiConnection::connected();
    if (connected && !wasConnected) {
      WifiConnection::printConnectionInfo();
      configTime(0, 0, "time.cloudflare.com", "pool.ntp.org", "time.google.com");
    }
    wasConnected = connected;
    if (!connected) {
      delay(100);
      continue;
    }
    // A failed routine position must not delay a queued SOS.
    if (pending.active && !pending.sos && uxQueueMessagesWaiting(sosQueue) > 0) {
      pending.active = false;
      retryMs = 0;
    }
    if (!pending.active) {
      const GpsReceiver::Position gps = GpsReceiver::snapshot();
      SosRequest request;
      if (xQueuePeek(sosQueue, &request, 0) == pdTRUE) {
        if (makePacket(pending, true, request.gps,
                       request.offline || now - request.queuedAt > 5000, request.battery)) {
          xQueueReceive(sosQueue, &request, 0);
        }
      } else if ((locatePending && (gps.fix || now - locateRequestedAt >= locateWaitMs)) ||
                 firstPosition || now - lastPositionAt >= periodMs) {
        if (makePacket(pending, false, gps, false, BatteryMonitor::snapshot())) {
          firstPosition = false;
          lastPositionAt = now;
          locatePending = false;
        }
      }
      if (pending.active) {
        attempts = 0;
        retryMs = 0;
      }
    }
    if (pending.active && (retryMs == 0 || now - lastAttemptAt >= retryMs)) {
      const bool accepted = postPacket(pending);
      lastAttemptAt = millis();
      if (accepted) {
        pending.active = false;
        retryMs = 0;
      } else {
        ++attempts;
        retryMs = min(30000UL, 1000UL << min(attempts - 1, 5U));
        // Replace a stale routine position after several failures; SOS is retained.
        if (!pending.sos && attempts >= 3) pending.active = false;
      }
    }
    delay(20);
  }
}
}

bool begin() {
  // Preserve the key used by the previous firmware, so seq does not restart at 1.
  if (!preferences.begin("cane-test", false)) return false;
  sosQueue = xQueueCreate(8, sizeof(SosRequest));
  if (sosQueue == nullptr) return false;
  return xTaskCreate(run, "telemetry", 12288, nullptr, 1, nullptr) == pdPASS;
}

void sendSos() {
  if (sosQueue == nullptr) return;
  const SosRequest request{GpsReceiver::snapshot(), BatteryMonitor::snapshot(), millis(),
                           !WifiConnection::connected()};
  if (xQueueSend(sosQueue, &request, 0) != pdTRUE) {
    Serial.println("SOS: queue full, event NOT queued");
  } else {
    Serial.println("SOS: queued for server delivery");
  }
}
}
