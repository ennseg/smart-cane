#pragma once
#include <cstddef>
#include <cstdint>
#include "FakeRangeBus.h"
constexpr int LOW = 0;
constexpr int HIGH = 1;
constexpr int OUTPUT_OPEN_DRAIN = 2;
constexpr int pdPASS = 1;
unsigned long millis();
void delay(unsigned long ms);
void digitalWrite(int pin, int level);
inline void pinMode(int, int) {}
inline int xTaskCreate(void (*)(void*), const char*, unsigned, void*, int, void*) { return pdPASS; }
struct FakeSerial {
  template <class T> void print(const T&) {}
  template <class T> void println(const T&) {}
  template <class... Args> void printf(const char*, Args...) {}
};
extern FakeSerial Serial;
