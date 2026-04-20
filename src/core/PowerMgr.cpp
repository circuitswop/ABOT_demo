#include "PowerMgr.h"

#include "HAL.h"

namespace ABOTInternal {

void PowerMgr::begin() {
  update();
}

void PowerMgr::update() {
  cachedVoltage = HAL::readBatteryVoltage();
  float v = cachedVoltage;
  float pct = (v - 3.2f) / (4.2f - 3.2f) * 100.0f;
  if (pct < 0.0f) pct = 0.0f;
  if (pct > 100.0f) pct = 100.0f;
  cachedPercent = (int)(pct + 0.5f);
}

float PowerMgr::voltage() const {
  return cachedVoltage;
}

int PowerMgr::percent() const {
  return cachedPercent;
}

bool PowerMgr::isLow() const {
  return cachedPercent <= 20;
}

} // namespace ABOTInternal
