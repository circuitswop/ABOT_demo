#include "LightSensor.h"

#include "../core/HAL.h"

using ABOTInternal::HAL;

void LightSensorDevice::begin() {
  // No-op; HAL handles hardware init.
}

int LightSensorDevice::percent() {
  return HAL::readLuxPercent();
}
