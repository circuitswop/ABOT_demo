#include "Joystick.h"

#include "../core/HAL.h"

using ABOTInternal::HAL;

void JoystickDevice::begin() {
  // No-op; HAL handles hardware init.
}

void JoystickDevice::update() {
  // Channel remap to match original demo behavior
  const int up = 4;
  const int down = 1;
  const int left = 3;
  const int right = 5;
  const int center = 2;
  int buttons[5] = {up, down, left, right, center};
  const unsigned long longPressTime = 1500;
  unsigned long currentTime = millis();

  lastAction = JoyNone;

  for (int i = 0; i < 5; i++) {
    int btn = buttons[i];
    bool isDown = (HAL::getMuxValue(btn) == 0);

    if (isDown && !pressed[i]) {
      pressed[i] = true;
      longTriggered[i] = false;
      pressStartTimes[i] = currentTime;
    } else if (isDown && pressed[i] && !longTriggered[i]) {
      if (currentTime - pressStartTimes[i] >= longPressTime) {
        longTriggered[i] = true;
        lastAction = (JoystickAction)(JoyUpLong + i);
        return;
      }
    } else if (!isDown && pressed[i]) {
      pressed[i] = false;
      if (!longTriggered[i]) {
        lastAction = (JoystickAction)(JoyUp + i);
        return;
      }
    }
  }
}

JoystickAction JoystickDevice::action() const {
  return lastAction;
}

bool JoystickDevice::isPressed(JoystickAction action) const {
  return lastAction == action;
}
