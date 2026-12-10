#pragma once
#include "BatteryModel.h"

namespace BatteryMonitor {
void begin();
void poll(uint32_t now);
Reading snapshot();
}
