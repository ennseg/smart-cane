#include "ObstacleFeedback.h"
#include "RangeReadings.h"
#include "VibrationMotor.h"
#include "BoardConfig.h"
#include <Adafruit_VL53L0X.h>
#include <VL53L1X.h>
#include <Wire.h>

namespace ObstacleFeedback {
namespace {
constexpr uint8_t defaultAddress = 0x29;
constexpr uint32_t retryMs = 2000;
enum class Model { Unknown, L0X, L1X };
struct Sensor {
  Adafruit_VL53L0X l0;
  VL53L1X l1;
  Model model = Model::Unknown;
  uint32_t lastAttemptAt = 0;
};
Sensor sensors[BoardConfig::rangeCount];
RangeReadings<BoardConfig::rangeCount> readings;

bool responds(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

int readId(uint16_t reg, bool wide, uint8_t count) {
  Wire.beginTransmission(defaultAddress);
  if (wide) Wire.write(uint8_t(reg >> 8));
  Wire.write(uint8_t(reg));
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom(defaultAddress, count) != count) return -1;
  int result = 0;
  while (count--) result = (result << 8) | Wire.read();
  return result;
}

void park(size_t i) {
  digitalWrite(BoardConfig::rangeShutdownPins[i], LOW);
  readings.failed(i);
  sensors[i].model = Model::Unknown;
  sensors[i].lastAttemptAt = millis();
}

bool startSensor(size_t i) {
  auto& sensor = sensors[i];
  const uint8_t address = BoardConfig::rangeAddresses[i];
  // Only the device being started may use 0x29. Never readdress another live chip.
  if (responds(defaultAddress) || responds(address)) {
    Serial.printf("ToF #%u: адрес занят до запуска; проверь отдельный XSHUT\n", unsigned(i + 1));
    return false;
  }
  VibrationMotor::update(noReading, millis()); // No latched pulse during calibration.
  digitalWrite(BoardConfig::rangeShutdownPins[i], HIGH); // Open-drain release.
  delay(100);
  const int id0 = readId(0xC0, false, 1);
  bool ready = false;
  if (id0 == 0xEE) {
    sensor.model = Model::L0X;
    ready = sensor.l0.begin(address, false, &Wire, Adafruit_VL53L0X::VL53L0X_SENSE_LONG_RANGE)
            && sensor.l0.startRangeContinuous(80);
  } else {
    const int id1 = readId(0x010F, true, 2);
    if (id1 == 0xEACC) {
      sensor.model = Model::L1X;
      // XSHUT restores 0x29: reset the driver's cached address as well.
      sensor.l1 = VL53L1X();
      sensor.l1.setBus(&Wire);
      sensor.l1.setTimeout(100);
      ready = sensor.l1.init();
      if (ready) {
        sensor.l1.setAddress(address);
        ready = sensor.l1.last_status == 0 && sensor.l1.setDistanceMode(VL53L1X::Long)
                && sensor.l1.setMeasurementTimingBudget(50000);
      }
      if (ready) {
        sensor.l1.startContinuous(80);
        ready = sensor.l1.last_status == 0;
      }
    } else {
      Serial.printf("ToF #%u: неизвестный/отсутствующий чип, ID8=%d ID16=%d\n",
                    unsigned(i + 1), id0, id1);
    }
  }
  if (!ready || !responds(address) || responds(defaultAddress)) {
    park(i); // Never leave a failed device at 0x29 before starting the next one.
    Serial.printf("ToF #%u (X=D%d, 0x%02X): OFFLINE, повтор через 2 с\n",
                  unsigned(i + 1), BoardConfig::rangeShutdownPins[i], address);
    return false;
  }
  readings.started(i, millis());
  sensor.lastAttemptAt = millis();
  Serial.printf("ToF #%u (X=D%d, 0x%02X): %s OK\n", unsigned(i + 1),
                BoardConfig::rangeShutdownPins[i], address,
                sensor.model == Model::L0X ? "VL53L0X" : "VL53L1X");
  return true;
}

bool startAll() {
  VibrationMotor::update(noReading, millis());
  for (size_t i = 0; i < BoardConfig::rangeCount; ++i) park(i);
  delay(10);
  if (responds(defaultAddress)) {
    Serial.println("ToF: 0x29 отвечает при всех XSHUT=LOW. Проверь четыре провода X.");
    return false;
  }
  unsigned online = 0;
  for (size_t i = 0; i < BoardConfig::rangeCount; ++i) {
    if (startSensor(i)) ++online;
    sensors[i].lastAttemptAt = millis();
  }
  Serial.printf("ToF: готовы %u/%u датчиков; вибрация по ближайшему достоверному\n",
                online, unsigned(BoardConfig::rangeCount));
  return true; // Missing channels are retried separately.
}

bool refresh(size_t i) {
  auto& sensor = sensors[i];
  bool ready = false;
  uint16_t mm = noReading;
  if (sensor.model == Model::L0X) {
    ready = sensor.l0.isRangeComplete();
    if (sensor.l0.Status != VL53L0X_ERROR_NONE) return false;
    if (ready) {
      mm = sensor.l0.readRangeResult();
      const uint8_t status = sensor.l0.readRangeStatus();
      if (sensor.l0.Status != VL53L0X_ERROR_NONE) return false;
      if (status != 0) mm = noReading;
    }
  } else {
    ready = sensor.l1.dataReady();
    if (sensor.l1.last_status != 0) return false;
    if (ready) {
      mm = sensor.l1.read(false);
      if (sensor.l1.last_status != 0 || sensor.l1.timeoutOccurred()) return false;
      const auto status = sensor.l1.ranging_data.range_status;
      if (status != VL53L1X::RangeValid && status != VL53L1X::RangeValidMinRangeClipped)
        mm = noReading;
    }
  }
  if (ready) readings.measured(i, mm, millis());
  return true;
}

void printReadings(uint32_t now) {
  Serial.print("ToF [см]:");
  for (size_t i = 0; i < BoardConfig::rangeCount; ++i) {
    Serial.printf(" #%u=", unsigned(i + 1));
    if (!readings.online(i)) Serial.print("OFF");
    else if (readings.reading(i, now) == noReading) Serial.print("--");
    else Serial.printf("%.1f", readings.reading(i, now) / 10.0);
  }
  const uint16_t nearest = readings.nearest(now);
  if (nearest == noReading) Serial.println(" | ближайший=--");
  else Serial.printf(" | ближайший=%.1f\n", nearest / 10.0);
}

void run(void*) {
  for (int pin : BoardConfig::rangeShutdownPins) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT_OPEN_DRAIN);
  }
  while (!Wire.begin(BoardConfig::rangeSda, BoardConfig::rangeScl, 50000)) {
    Serial.println("ToF: ошибка запуска I2C; повтор через 2 с");
    delay(retryMs);
  }
  Wire.setTimeOut(50);
  bool busReady = startAll();
  uint32_t lastBusAttemptAt = millis();
  uint32_t lastLogAt = millis();
  for (;;) {
    if (!busReady) {
      VibrationMotor::update(noReading, millis());
      if (uint32_t(millis() - lastBusAttemptAt) >= retryMs) {
        busReady = startAll();
        lastBusAttemptAt = millis();
      }
      delay(10);
      continue;
    }
    for (size_t i = 0; i < BoardConfig::rangeCount; ++i) {
      if (readings.online(i) && (!refresh(i) || readings.stalled(i, millis()))) {
        Serial.printf("ToF #%u: ошибка обмена/таймаут; отключён до повтора\n", unsigned(i + 1));
        park(i);
      }
    }
    uint32_t now = millis();
    VibrationMotor::update(readings.nearest(now), now);
    // At most one restart per pass. Calibration explicitly turns the motor off.
    // GPS, SOS and HTTP continue independently of this task.
    for (size_t i = 0; i < BoardConfig::rangeCount; ++i) {
      if (!readings.online(i) && uint32_t(now - sensors[i].lastAttemptAt) >= retryMs) {
        if (responds(defaultAddress)) {
          Serial.println("ToF: датчик вернулся на 0x29; переназначение всех адресов");
          busReady = startAll();
          lastBusAttemptAt = millis();
        } else {
          startSensor(i);
          sensors[i].lastAttemptAt = millis();
        }
        break;
      }
    }
    now = millis();
    if (uint32_t(now - lastLogAt) >= 500) {
      printReadings(now);
      lastLogAt = now;
    }
    delay(10);
  }
}
}

void begin() {
  VibrationMotor::begin();
  if (xTaskCreate(run, "four-ranges", 12288, nullptr, 1, nullptr) != pdPASS)
    Serial.println("ToF: ошибка запуска задачи четырёх датчиков");
}
}
