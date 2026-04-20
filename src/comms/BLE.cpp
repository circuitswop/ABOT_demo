#include "BLE.h"

#define CUSTOM_SETTINGS
#define INCLUDE_GAMEPAD_MODULE
#include <DabbleESP32.h>

void BLEController::begin() {
  Dabble.begin("ABOT_V1");
}

void BLEController::update() {
  Dabble.processInput();
  float x = GamePad.getXaxisData();
  float y = GamePad.getYaxisData();
  float x_scaled = x * (100.0f / 7.0f);
  float y_scaled = y * (100.0f / 7.0f);
  float speed_f = sqrt(x_scaled * x_scaled + y_scaled * y_scaled);
  if (speed_f > 100.0f) speed_f = 100.0f;
  remoteSpeed = (int)((speed_f / 100.0f) * 255.0f + 0.5f);
  float direction_f = atan2(y_scaled, x_scaled) * 180.0f / PI;
  if (direction_f < 0) direction_f += 360.0f;
  remoteAngle = (int)(direction_f + 0.5f);
  if (remoteAngle >= 360) remoteAngle = 0;

  buttons[BLETriangle] = GamePad.isTrianglePressed();
  buttons[BLECircle] = GamePad.isCirclePressed();
  buttons[BLECross] = GamePad.isCrossPressed();
  buttons[BLESquare] = GamePad.isSquarePressed();
  buttons[BLEStart] = GamePad.isStartPressed();
  buttons[BLESelect] = GamePad.isSelectPressed();

  if (x != 0 || y != 0) connected = true;
}

bool BLEController::isConnected() const {
  return connected;
}

int BLEController::getRemoteAngle() const {
  return remoteAngle;
}

int BLEController::getRemoteSpeed() const {
  return remoteSpeed;
}

bool BLEController::isButtonPressed(BLEButton button) const {
  if (button < BLETriangle || button > BLESelect) return false;
  return buttons[button];
}
