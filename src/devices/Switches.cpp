#include "Switches.h"

#include "../core/HAL.h"

using ABOTInternal::HAL;

void SwitchesDevice::begin() {
  // No-op; HAL handles hardware init.
}

bool SwitchesDevice::get(int index) {
  if (index < 0 || index > 3) return false;
  int channel = 10 + index;
  return (HAL::getMuxValue(channel) == 1);
}
