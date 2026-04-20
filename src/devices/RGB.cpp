#include "RGB.h"

void RGBDevice::begin() {
  // Not available in this firmware build.
}

void RGBDevice::setColor(int r, int g, int b) {
  (void)r;
  (void)g;
  (void)b;
}

void RGBDevice::off() {
  setColor(0, 0, 0);
}
