#include "DistanceSensor.h"

#include "../core/HAL.h"

using ABOTInternal::HAL;

void DistanceSensorDevice::begin() {
  // No-op; HAL handles hardware init.
}

int DistanceSensorDevice::getRange() {
  float cm = HAL::readUltrasonicCm();
  int mm = (int)(cm * 10.0f);
  if (mm < 0) mm = 0;
  if (mm > 2000) mm = 2000;
  return mm;
}

bool DistanceSensorDevice::isObstacle(int thresholdMm) {
  if (thresholdMm < 0) thresholdMm = 0;
  return getRange() <= thresholdMm;
}
