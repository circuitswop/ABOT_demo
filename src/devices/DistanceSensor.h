#pragma once

class DistanceSensorDevice {
public:
  void begin();
  int getRange(); // mm
  bool isObstacle(int thresholdMm);
};
