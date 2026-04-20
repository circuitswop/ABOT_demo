#include "Potentiometer.h"

#include "../core/HAL.h"

using ABOTInternal::HAL;

void PotentiometerDevice::begin() {
  // No-op; HAL handles hardware init.
}

int PotentiometerDevice::percent() {
  return HAL::readPotPercent();
}
