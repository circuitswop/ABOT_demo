#pragma once

class MotorDevice {
public:
  void begin();
  void setSpeed(int left, int right);
  void stop();
};
