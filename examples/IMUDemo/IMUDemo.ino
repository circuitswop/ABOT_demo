#include <ABOT.h>

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  IMU.begin();
  IMU.startCalibration();
  Serial.println("IMU example");
}

void loop() {
  ABOT.update();

  bool available = IMU.available();
  int roll = 0;
  int pitch = 0;
  int yaw = 0;
  int accelRoll = 0;
  int accelPitch = 0;
  int accelYaw = 0;

  if (available) {
    IMU.getEuler(roll, pitch, yaw);
    IMU.getAccelAngles(accelRoll, accelPitch, accelYaw);
  }

  Serial.print("Available: ");
  Serial.print(available ? "YES" : "NO");
  Serial.print("  Euler: ");
  Serial.print(roll);
  Serial.print(",");
  Serial.print(pitch);
  Serial.print(",");
  Serial.print(yaw);
  Serial.print("  AccelAngles: ");
  Serial.print(accelRoll);
  Serial.print(",");
  Serial.print(accelPitch);
  Serial.print(",");
  Serial.print(accelYaw);
  Serial.print("  TempC: ");
  Serial.print(IMU.temperatureC(), 1);
  Serial.print("  CalActive: ");
  Serial.print(IMU.calibrationActive() ? "YES" : "NO");
  Serial.print("  CalProgress: ");
  Serial.print(IMU.calibrationProgress());
  Serial.print("%  Calibrated: ");
  Serial.println(IMU.isCalibrated() ? "YES" : "NO");

  delay(300);
}
