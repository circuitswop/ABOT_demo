#include "ABOT.h"

#include "core/HAL.h"

using ABOTInternal::HAL;

ABOTClass ABOT;
MotorDevice Motor;
DistanceSensorDevice DistanceSensor;
LineSensorDevice LineSensor;
DisplayDevice Display;
AudioDevice Audio;
IMUDevice IMU;
CompassDevice Compass;
GPSDevice GPS;
StorageDevice Storage;
BatteryDevice Battery;
RGBDevice RGB;
JoystickDevice Joystick;
SwitchesDevice Switches;
PotentiometerDevice Potentiometer;
LightSensorDevice LightSensor;
StatusLEDDevice StatusLED;
BLEController BLE;
WiFiMgr WiFiManager;

void ABOTClass::begin() {
  HAL::begin();
  Motor.begin();
  Display.begin();
  Audio.begin();
  Compass.begin();
  Storage.begin();
  Battery.begin();
  GPS.begin();
  Joystick.begin();
  Potentiometer.begin();
  LightSensor.begin();
  StatusLED.begin();
  BLE.begin();
  WiFiManager.beginOff();
}

void ABOTClass::update() {
  HAL::update();
  Battery.update();
  Joystick.update();
  BLE.update();
}
