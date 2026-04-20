#pragma once

namespace ABOTInternal {

class PowerMgr {
public:
  void begin();
  void update();
  float voltage() const;
  int percent() const;
  bool isLow() const;

private:
  float cachedVoltage = 3.7f;
  int cachedPercent = 50;
};

} // namespace ABOTInternal
