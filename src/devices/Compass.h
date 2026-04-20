#pragma once

#include <stdint.h>

class CompassDevice {
public:
  void begin();
  bool available() const;
  bool readRaw(int16_t &x, int16_t &y, int16_t &z);
  float headingDeg();
};
