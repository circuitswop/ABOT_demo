#include "Compass.h"

#include <math.h>
#include <Arduino.h>
#include <Wire.h>

static bool s_compassAvailable = false;

static constexpr uint8_t QMC_ADDR = 0x0D;

static bool writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(QMC_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return (Wire.endTransmission() == 0);
}

static bool readRegs(uint8_t reg, uint8_t* buf, uint8_t len) {
  Wire.beginTransmission(QMC_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission() != 0) return false;
  uint8_t got = Wire.requestFrom(QMC_ADDR, len);
  if (got != len) return false;
  for (uint8_t i = 0; i < len; i++) {
    buf[i] = Wire.read();
  }
  return true;
}

void CompassDevice::begin() {
  Wire.beginTransmission(QMC_ADDR);
  if (Wire.endTransmission() != 0) {
    s_compassAvailable = false;
    return;
  }
  // Configure QMC5883L: 50Hz ODR, OSR=512, 2G range, continuous mode
  bool ok = true;
  ok &= writeReg(0x0B, 0x01); // Control register 2: set 50Hz ODR
  ok &= writeReg(0x09, 0x1D); // Control register 1: continuous mode, OSR=512, 2G range
  s_compassAvailable = ok;
}

bool CompassDevice::available() const {
  return s_compassAvailable;
}

bool CompassDevice::readRaw(int16_t &x, int16_t &y, int16_t &z) {
  if (!s_compassAvailable) return false;

  uint8_t buf[6];
  if (!readRegs(0x00, buf, 6)) return false;
  x = (int16_t)((buf[1] << 8) | buf[0]);
  y = (int16_t)((buf[3] << 8) | buf[2]);
  z = (int16_t)((buf[5] << 8) | buf[4]);
  return true;
}

float CompassDevice::headingDeg() {
  if (!s_compassAvailable) return 0.0f;

  int16_t x = 0;
  int16_t y = 0;
  int16_t z = 0;
  if (!readRaw(x, y, z)) return 0.0f;
  float heading = atan2((float)y, (float)x);
  if (heading < 0.0f) heading += 2.0f * PI;
  return heading * 180.0f / PI;
}
