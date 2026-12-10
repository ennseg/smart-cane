#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <climits>
#include <cmath>
using byte = uint8_t;
unsigned long millis();
constexpr double PI = 3.14159265358979323846;
constexpr double TWO_PI = 2 * PI;
inline double radians(double value) { return value * PI / 180.0; }
inline double degrees(double value) { return value * 180.0 / PI; }
template <typename T> T sq(T value) { return value * value; }
