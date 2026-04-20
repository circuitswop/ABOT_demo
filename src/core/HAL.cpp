#include "HAL.h"

#include <Wire.h>
#include <math.h>
#include <MPU6050.h>
#include <Adafruit_VL53L0X.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include "driver/i2s.h"

#include "Pins.h"

namespace ABOTInternal {

static Adafruit_SSD1306 s_display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
static MPU6050 s_mpu;
static bool s_imuOk = false;
static unsigned long s_prevTime = 0;
static float s_roll = 0.0f;
static float s_pitch = 0.0f;
static float s_yaw = 0.0f;
static float s_accRoll = 0.0f;
static float s_accPitch = 0.0f;
static float s_accYaw = 0.0f;
static unsigned long s_lastImuRetry = 0;
static float s_temperatureC = 24.6f;
static bool s_imuCalibrated = false;
static bool s_imuCalibrating = false;
static int s_imuCalCount = 0;
static const int s_imuCalTarget = 200;
static float s_accBiasX = 0.0f;
static float s_accBiasY = 0.0f;
static float s_accBiasZ = 0.0f;
static float s_gyroBiasX = 0.0f;
static float s_gyroBiasY = 0.0f;
static float s_gyroBiasZ = 0.0f;
static float s_accSumX = 0.0f;
static float s_accSumY = 0.0f;
static float s_accSumZ = 0.0f;
static float s_gyroSumX = 0.0f;
static float s_gyroSumY = 0.0f;
static float s_gyroSumZ = 0.0f;

static int s_muxValues[16] = {0};
static const bool s_isDigital[16] = {
  0, 1, 1, 1, 1, 1, 0, 0,
  0, 0, 1, 1, 1, 1, 0, 0
};

static bool s_lineSensors[4] = {false, false, false, false};
static const int s_lineThreshold = 2000;
static constexpr float kTofOutOfRangeCm = 400.0f;
static constexpr unsigned long kTofReadIntervalMs = 50;
static constexpr unsigned long kTofRetryIntervalMs = 1000;

static float s_batteryVoltage = 3.7f;
static float s_ultrasonicCm = kTofOutOfRangeCm;
static float s_lastUltrasonicCm = kTofOutOfRangeCm;
static int s_luxPercent = 20;
static int s_potPercent = 20;

bool HAL::sdReady = false;
static bool s_i2sInited = false;
static Adafruit_VL53L0X s_tof;
static bool s_tofOk = false;
static bool s_tofContinuousStarted = false;
static unsigned long s_lastTofRetry = 0;

static void updateBatteryLuxPot() {
  s_potPercent = map(s_muxValues[0], 0, 4095, 0, 100);
  s_batteryVoltage = 0.5f + (1.07f * (6.6f * (s_muxValues[14] / 4095.0f)));
  // Invert LDR: higher light => lower percent.
  s_luxPercent = map(s_muxValues[15], 0, 4095, 100, 0);
}

void HAL::begin() {
  pinMode(MUX_S0, OUTPUT);
  pinMode(MUX_S1, OUTPUT);
  pinMode(MUX_S2, OUTPUT);
  pinMode(MUX_S3, OUTPUT);
  pinMode(MUX_SIG, INPUT);

  Wire.begin(I2C_SDA, I2C_SCL);
  delay(50);
  sdReady = SD.begin(SD_CS);
  s_display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  s_display.clearDisplay();
  s_display.setTextColor(SSD1306_WHITE);

  s_mpu.initialize();
  s_imuOk = s_mpu.testConnection();
  s_prevTime = millis();
  s_tofOk = s_tof.begin();
  if (s_tofOk) {
    s_tofContinuousStarted = s_tof.startRangeContinuous(kTofReadIntervalMs);
    if (!s_tofContinuousStarted) s_tofOk = false;
  }
}

void HAL::update() {
  updateMux();
  updateBatteryLuxPot();
  updateUltrasonic();
  updateImu();
}

Adafruit_SSD1306& HAL::display() {
  return s_display;
}

void HAL::selectMuxChannel(uint8_t channel) {
  digitalWrite(MUX_S0, (channel & 0x01));
  digitalWrite(MUX_S1, (channel & 0x02));
  digitalWrite(MUX_S2, (channel & 0x04));
  digitalWrite(MUX_S3, (channel & 0x08));
  delayMicroseconds(15);
}

int HAL::readMuxAnalog(uint8_t channel) {
  selectMuxChannel(channel);
  return analogRead(MUX_SIG);
}

bool HAL::readMuxDigital(uint8_t channel) {
  int val = readMuxAnalog(channel);
  return (val > 2000);
}

int HAL::getMuxValue(uint8_t channel) {
  if (channel >= 16) return 0;
  return s_muxValues[channel];
}

void HAL::updateMux() {
  for (int i = 0; i < 16; i++) {
    int val = readMuxAnalog((uint8_t)i);
    if (s_isDigital[i]) {
      s_muxValues[i] = (val > 2000) ? 1 : 0;
    } else {
      s_muxValues[i] = val;
    }
  }
  for (int x = 0; x < 4; x++) {
    s_lineSensors[3 - x] = (s_muxValues[6 + x] >= s_lineThreshold);
  }
}

void HAL::readLineSensors(bool out[4]) {
  for (int i = 0; i < 4; i++) out[i] = s_lineSensors[i];
}

void HAL::readLineSensorsAnalog(int out[4]) {
  for (int i = 0; i < 4; i++) out[i] = s_muxValues[6 + i];
}

int HAL::readLineThreshold() {
  return s_lineThreshold;
}

int HAL::readPotPercent() {
  return s_potPercent;
}

int HAL::readLuxPercent() {
  return s_luxPercent;
}

float HAL::readBatteryVoltage() {
  return s_batteryVoltage;
}

void HAL::updateUltrasonic() {
  const unsigned long now = millis();
  if (!s_tofOk) {
    if (now - s_lastTofRetry >= kTofRetryIntervalMs) {
      s_lastTofRetry = now;
      s_tofOk = s_tof.begin();
      if (s_tofOk) {
        s_tofContinuousStarted = s_tof.startRangeContinuous(kTofReadIntervalMs);
        if (!s_tofContinuousStarted) s_tofOk = false;
      }
    }
    if (!s_tofOk) {
      s_ultrasonicCm = kTofOutOfRangeCm;
      return;
    }
  }

  if (!s_tof.isRangeComplete()) return;

  const uint16_t rangeMm = s_tof.readRangeResult();
  const uint8_t rangeStatus = s_tof.readRangeStatus();
  if (rangeStatus != 4 && rangeMm > 0) {
    s_lastUltrasonicCm = rangeMm / 10.0f;
    s_ultrasonicCm = s_lastUltrasonicCm;
  } else {
    s_ultrasonicCm = kTofOutOfRangeCm;
  }
}

float HAL::readUltrasonicCm() {
  return s_ultrasonicCm;
}

void HAL::motorWrite(int pin1, int pin2, int speed) {
  speed = constrain(speed, -255, 255);
  if (speed >= 0) {
    analogWrite(pin1, speed);
    analogWrite(pin2, 0);
  } else {
    analogWrite(pin1, 0);
    analogWrite(pin2, -speed);
  }
}

void HAL::brake() {
  analogWrite(RIGHT_MOTOR_A, 0);
  analogWrite(RIGHT_MOTOR_B, 0);
  analogWrite(LEFT_MOTOR_A, 0);
  analogWrite(LEFT_MOTOR_B, 0);
}

bool HAL::sdBegin() {
  if (!sdReady) sdReady = SD.begin(SD_CS);
  return sdReady;
}

std::vector<String> HAL::listWavFiles(const char* dirPath) {
  std::vector<String> files;
  if (!sdBegin()) return files;
  File dir = SD.open(dirPath);
  if (!dir || !dir.isDirectory()) return files;
  while (true) {
    File entry = dir.openNextFile();
    if (!entry) break;
    if (!entry.isDirectory()) {
      String fullName = entry.name();
      String lower = fullName;
      lower.toLowerCase();
      if (lower.endsWith(".wav")) {
        int slashPos = fullName.lastIndexOf('/');
        String baseName = (slashPos >= 0) ? fullName.substring(slashPos + 1) : fullName;
        files.push_back(baseName);
      }
    }
    entry.close();
  }
  dir.close();
  return files;
}

void HAL::i2sInit(uint32_t sample_rate) {
  if (s_i2sInited) {
    i2s_driver_uninstall(I2S_NUM_0);
    s_i2sInited = false;
  }
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = sample_rate,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = 0,
    .dma_buf_count = 8,
    .dma_buf_len = 256,
    .use_apll = false,
    .tx_desc_auto_clear = true,
    .fixed_mclk = 0
  };
  i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_BCLK,
    .ws_io_num = I2S_LRCK,
    .data_out_num = I2S_DOUT,
    .data_in_num = I2S_PIN_NO_CHANGE
  };
  i2s_set_pin(I2S_NUM_0, &pin_config);
  i2s_set_clk(I2S_NUM_0, sample_rate, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_STEREO);
  s_i2sInited = true;
}

bool HAL::streamWav(const char* filename,
                    volatile bool* requestNew,
                    volatile bool* paused,
                    int* volumePercent) {
  if (!sdBegin()) return false;
  File file = SD.open(filename);
  if (!file) return false;

  uint8_t header[44];
  if (file.read(header, 44) != 44) {
    file.close();
    return false;
  }

  uint32_t sampleRate =
      header[24] |
      (header[25] << 8) |
      (header[26] << 16) |
      (header[27] << 24);
  i2sInit(sampleRate);

  const size_t bufferSize = 2048;
  uint8_t buffer1[bufferSize];
  uint8_t buffer2[bufferSize];
  bool useBuf1 = true;
  size_t bytesWritten = 0;
  static uint8_t silence[512] = {0};

  while (file.available() && !(*requestNew)) {
    while (*paused && !(*requestNew)) {
      i2s_write(I2S_NUM_0, silence, sizeof(silence), &bytesWritten, portMAX_DELAY);
      vTaskDelay(1);
    }
    if (*requestNew) break;
    uint8_t* buf = useBuf1 ? buffer1 : buffer2;
    size_t bytesRead = file.read(buf, bufferSize);
    if (bytesRead == 0) break;
    float volNorm = (*volumePercent) / 100.0f;
    float gain = volNorm * 2.0f;
    for (size_t i = 0; i + 1 < bytesRead; i += 2) {
      int16_t s = buf[i] | (buf[i + 1] << 8);
      float fs = (float)s * gain;
      if (fs > 32767.0f) fs = 32767.0f;
      if (fs < -32768.0f) fs = -32768.0f;
      int16_t s2 = (int16_t)fs;
      buf[i] = s2 & 0xFF;
      buf[i + 1] = (s2 >> 8) & 0xFF;
    }
    i2s_write(I2S_NUM_0, buf, bytesRead, &bytesWritten, portMAX_DELAY);
    useBuf1 = !useBuf1;
  }
  file.close();
  return true;
}

bool HAL::imuAvailable() {
  return s_imuOk;
}

void HAL::imuStartCalibration() {
  s_accSumX = s_accSumY = s_accSumZ = 0.0f;
  s_gyroSumX = s_gyroSumY = s_gyroSumZ = 0.0f;
  s_imuCalCount = 0;
  s_imuCalibrated = false;
  s_imuCalibrating = true;
}

bool HAL::imuCalibrationActive() {
  return s_imuCalibrating;
}

int HAL::imuCalibrationProgress() {
  if (!s_imuCalibrating) return 100;
  int pct = (s_imuCalCount * 100) / s_imuCalTarget;
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  return pct;
}

bool HAL::imuIsCalibrated() {
  return s_imuCalibrated;
}

void HAL::updateImu() {
  if (!s_imuOk) {
    unsigned long nowRetry = millis();
    if (nowRetry - s_lastImuRetry >= 1000) {
      s_lastImuRetry = nowRetry;
      s_imuOk = s_mpu.testConnection();
    }
  }
  unsigned long now = millis();
  float dt = (now - s_prevTime) / 1000.0f;
  s_prevTime = now;

  float accX = s_mpu.getAccelerationX() / 16384.0f;
  float accY = s_mpu.getAccelerationY() / 16384.0f;
  float accZ = s_mpu.getAccelerationZ() / 16384.0f;
  float gyroX = s_mpu.getRotationX() / 131.0f;
  float gyroY = s_mpu.getRotationY() / 131.0f;
  float gyroZ = s_mpu.getRotationZ() / 131.0f;
  s_temperatureC = (s_mpu.getTemperature() / 340.0f) + 36.53f - 25.0f;

  // IMU calibration when requested: keep the device still for best results.
  if (s_imuCalibrating)
  {
    s_accSumX += accX;
    s_accSumY += accY;
    s_accSumZ += accZ;
    s_gyroSumX += gyroX;
    s_gyroSumY += gyroY;
    s_gyroSumZ += gyroZ;
    s_imuCalCount++;
    if (s_imuCalCount >= s_imuCalTarget)
    {
      float inv = 1.0f / (float)s_imuCalCount;
      float avgAccX = s_accSumX * inv;
      float avgAccY = s_accSumY * inv;
      float avgAccZ = s_accSumZ * inv;
      s_gyroBiasX = s_gyroSumX * inv;
      s_gyroBiasY = s_gyroSumY * inv;
      s_gyroBiasZ = s_gyroSumZ * inv;
      // Accel bias so that flat = (0,0,1g).
      s_accBiasX = avgAccX;
      s_accBiasY = avgAccY;
      s_accBiasZ = avgAccZ - 1.0f;
      s_imuCalibrated = true;
      s_imuCalibrating = false;
      // Reset integrated angles after calibration to avoid a jump.
      s_roll = 0.0f;
      s_pitch = 0.0f;
      s_yaw = 0.0f;
    }
  }

  if (s_imuCalibrated)
  {
    accX -= s_accBiasX;
    accY -= s_accBiasY;
    accZ -= s_accBiasZ;
    gyroX -= s_gyroBiasX;
    gyroY -= s_gyroBiasY;
    gyroZ -= s_gyroBiasZ;
  }

  float accRoll  = atan2(accY, accZ) * 180.0f / PI;
  float accPitch = atan2(-accX, sqrt(accY * accY + accZ * accZ)) * 180.0f / PI;
  float accYaw   = atan2(accZ, sqrt(accX * accX + accY * accY)) * 180.0f / PI;

  s_roll  += gyroX * dt;
  s_pitch += gyroY * dt;
  s_yaw   += gyroZ * dt;

  const float alpha = 0.98f;
  s_roll  = alpha * s_roll  + (1 - alpha) * accRoll;
  s_pitch = alpha * s_pitch + (1 - alpha) * accPitch;

  s_roll = fmod((s_roll + 360.0f), 360.0f);
  s_pitch = fmod((s_pitch + 360.0f), 360.0f);
  s_yaw = fmod((s_yaw + 360.0f), 360.0f);
  s_accRoll = fmod((accRoll + 360.0f), 360.0f);
  s_accPitch = fmod((accPitch + 360.0f), 360.0f);
  s_accYaw = fmod((accYaw + 360.0f), 360.0f);
}

void HAL::getImuEuler(int& roll, int& pitch, int& yaw) {
  roll = (int)s_roll;
  pitch = (int)s_pitch;
  yaw = (int)s_yaw;
}

void HAL::getImuAccelAngles(int& roll, int& pitch, int& yaw) {
  roll = (int)s_accRoll;
  pitch = (int)s_accPitch;
  yaw = (int)s_accYaw;
}

float HAL::getTemperatureC() {
  return s_temperatureC;
}

} // namespace ABOTInternal
