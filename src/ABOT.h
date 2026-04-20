#pragma once

#include <Arduino.h>

#include "devices/Motor.h"
#include "devices/DistanceSensor.h"
#include "devices/LineSensor.h"
#include "devices/Display.h"
#include "devices/Audio.h"
#include "devices/IMU.h"
#include "devices/Compass.h"
#include "devices/GPS.h"
#include "devices/Storage.h"
#include "devices/Battery.h"
#include "devices/RGB.h"
#include "devices/Joystick.h"
#include "devices/Switches.h"
#include "devices/Potentiometer.h"
#include "devices/LightSensor.h"
#include "devices/StatusLED.h"

#include "comms/BLE.h"
#include "comms/WiFiMgr.h"

class ABOTClass {
public:
  void begin();
  void update();
};

extern ABOTClass ABOT;
extern MotorDevice Motor;
extern DistanceSensorDevice DistanceSensor;
extern LineSensorDevice LineSensor;
extern DisplayDevice Display;
extern AudioDevice Audio;
extern IMUDevice IMU;
extern CompassDevice Compass;
extern GPSDevice GPS;
extern StorageDevice Storage;
extern BatteryDevice Battery;
extern RGBDevice RGB;
extern JoystickDevice Joystick;
extern SwitchesDevice Switches;
extern PotentiometerDevice Potentiometer;
extern LightSensorDevice LightSensor;
extern StatusLEDDevice StatusLED;
extern BLEController BLE;
extern WiFiMgr WiFiManager;
