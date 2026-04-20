#pragma once

class IMUDevice {
public:
  void begin();
  bool available() const;
  void getEuler(int& roll, int& pitch, int& yaw);
  void getAccelAngles(int& roll, int& pitch, int& yaw);
  float temperatureC();
  void startCalibration();
  bool calibrationActive() const;
  int calibrationProgress() const;
  bool isCalibrated() const;
};
