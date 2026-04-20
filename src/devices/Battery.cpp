#include "Battery.h"

#include "../core/PowerMgr.h"

static ABOTInternal::PowerMgr s_power;

void BatteryDevice::begin() {
  s_power.begin();
}

void BatteryDevice::update() {
  s_power.update();
  cachedVoltage = s_power.voltage();
  cachedPercent = s_power.percent();
}

float BatteryDevice::voltage() {
  return cachedVoltage;
}

int BatteryDevice::percent() {
  return cachedPercent;
}

bool BatteryDevice::isLow() {
  return s_power.isLow();
}
