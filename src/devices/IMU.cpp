#include "IMU.h"

#include "../core/HAL.h"

using ABOTInternal::HAL;

void IMUDevice::begin() {
  // No-op; HAL handles hardware init.
}

bool IMUDevice::available() const {
  return HAL::imuAvailable();
}

void IMUDevice::getEuler(int& roll, int& pitch, int& yaw) {
  HAL::getImuEuler(roll, pitch, yaw);
}

void IMUDevice::getAccelAngles(int& roll, int& pitch, int& yaw) {
  HAL::getImuAccelAngles(roll, pitch, yaw);
}

float IMUDevice::temperatureC() {
  return HAL::getTemperatureC();
}

void IMUDevice::startCalibration() {
  HAL::imuStartCalibration();
}

bool IMUDevice::calibrationActive() const {
  return HAL::imuCalibrationActive();
}

int IMUDevice::calibrationProgress() const {
  return HAL::imuCalibrationProgress();
}

bool IMUDevice::isCalibrated() const {
  return HAL::imuIsCalibrated();
}
