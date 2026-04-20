#pragma once

#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include <vector>

namespace ABOTInternal {

class HAL {
public:
  static void begin();
  static void update();

  static Adafruit_SSD1306& display();

  static int  readMuxAnalog(uint8_t channel);
  static bool readMuxDigital(uint8_t channel);
  static int  getMuxValue(uint8_t channel);

  static void readLineSensors(bool out[4]);
  static void readLineSensorsAnalog(int out[4]);
  static int  readLineThreshold();

  static int   readPotPercent();
  static int   readLuxPercent();
  static float readBatteryVoltage();
  static float readUltrasonicCm();

  static void motorWrite(int pin1, int pin2, int speed);
  static void brake();

  static bool sdBegin();
  static std::vector<String> listWavFiles(const char* dirPath);

  static void i2sInit(uint32_t sample_rate);
  static bool streamWav(const char* filename,
                        volatile bool* requestNew,
                        volatile bool* paused,
                        int* volumePercent);

  static bool imuAvailable();
  static void getImuEuler(int& roll, int& pitch, int& yaw);
  static void getImuAccelAngles(int& roll, int& pitch, int& yaw);
  static float getTemperatureC();
  static void imuStartCalibration();
  static bool imuCalibrationActive();
  static int imuCalibrationProgress();
  static bool imuIsCalibrated();

private:
  static void selectMuxChannel(uint8_t channel);
  static void updateImu();
  static void updateMux();
  static void updateUltrasonic();

  static bool sdReady;
};

} // namespace ABOTInternal
