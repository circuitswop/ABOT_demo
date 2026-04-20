#pragma once

class BatteryDevice {
public:
  void begin();
  void update();
  float voltage();
  int percent();
  bool isLow();

private:
  float cachedVoltage = 3.7f;
  int cachedPercent = 50;
};
