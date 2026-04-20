#include "LineSensor.h"

#include "../core/HAL.h"

using ABOTInternal::HAL;

void LineSensorDevice::begin() {
  // No-op; HAL handles hardware init.
}

int LineSensorDevice::readPosition() {
  bool s[4] = {false, false, false, false};
  HAL::readLineSensors(s);
  int error = 0;
  if (s[0]) error -= 3;
  if (s[1]) error -= 1;
  if (s[2]) error += 1;
  if (s[3]) error += 3;
  int pos = map(error, -6, 6, -100, 100);
  return pos;
}

bool LineSensorDevice::onLine() {
  bool s[4] = {false, false, false, false};
  HAL::readLineSensors(s);
  return s[0] || s[1] || s[2] || s[3];
}

void LineSensorDevice::readRaw(bool out[4]) {
  HAL::readLineSensors(out);
}

void LineSensorDevice::readAnalog(int out[4]) {
  HAL::readLineSensorsAnalog(out);
}
