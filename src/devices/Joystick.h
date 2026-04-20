#pragma once

enum JoystickAction {
  JoyNone = 0,
  JoyUp,
  JoyDown,
  JoyLeft,
  JoyRight,
  JoyCenter,
  JoyUpLong,
  JoyDownLong,
  JoyLeftLong,
  JoyRightLong,
  JoyCenterLong
};

class JoystickDevice {
public:
  void begin();
  void update();
  JoystickAction action() const;
  bool isPressed(JoystickAction action) const;

private:
  JoystickAction lastAction = JoyNone;
  unsigned long pressStartTimes[5] = {0};
  bool pressed[5] = {false, false, false, false, false};
  bool longTriggered[5] = {false, false, false, false, false};
};
