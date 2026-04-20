#pragma once

enum BLEButton {
  BLETriangle = 0,
  BLECircle,
  BLECross,
  BLESquare,
  BLEStart,
  BLESelect
};

class BLEController {
public:
  void begin();
  void update();
  bool isConnected() const;
  int getRemoteAngle() const;
  int getRemoteSpeed() const;
  bool isButtonPressed(BLEButton button) const;

private:
  int remoteAngle = 0;
  int remoteSpeed = 0;
  bool connected = false;
  bool buttons[6] = {false, false, false, false, false, false};
};
