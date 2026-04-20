#include <ABOT.h>

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  BLE.begin();
  Serial.println("Bluetooth example");
}

void loop() {
  ABOT.update();

  Serial.print("Connected: ");
  Serial.print(BLE.isConnected() ? "YES" : "NO");
  Serial.print("  Angle: ");
  Serial.print(BLE.getRemoteAngle());
  Serial.print("  Speed: ");
  Serial.print(BLE.getRemoteSpeed());
  Serial.print("  Triangle: ");
  Serial.print(BLE.isButtonPressed(BLETriangle) ? "1" : "0");
  Serial.print(" Circle: ");
  Serial.print(BLE.isButtonPressed(BLECircle) ? "1" : "0");
  Serial.print(" Cross: ");
  Serial.print(BLE.isButtonPressed(BLECross) ? "1" : "0");
  Serial.print(" Square: ");
  Serial.print(BLE.isButtonPressed(BLESquare) ? "1" : "0");
  Serial.print(" Start: ");
  Serial.print(BLE.isButtonPressed(BLEStart) ? "1" : "0");
  Serial.print(" Select: ");
  Serial.println(BLE.isButtonPressed(BLESelect) ? "1" : "0");

  delay(150);
}
