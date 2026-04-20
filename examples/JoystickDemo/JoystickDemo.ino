#include <ABOT.h>

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  Joystick.begin();
  Serial.println("Joystick example");
}

void loop() {
  ABOT.update();

  JoystickAction action = Joystick.action();
  Serial.print("Action: ");
  Serial.print((int)action);
  Serial.print("  Up: ");
  Serial.print(Joystick.isPressed(JoyUp) ? "1" : "0");
  Serial.print(" Down: ");
  Serial.print(Joystick.isPressed(JoyDown) ? "1" : "0");
  Serial.print(" Left: ");
  Serial.print(Joystick.isPressed(JoyLeft) ? "1" : "0");
  Serial.print(" Right: ");
  Serial.print(Joystick.isPressed(JoyRight) ? "1" : "0");
  Serial.print(" Center: ");
  Serial.print(Joystick.isPressed(JoyCenter) ? "1" : "0");
  Serial.print(" UpLong: ");
  Serial.print(Joystick.isPressed(JoyUpLong) ? "1" : "0");
  Serial.print(" DownLong: ");
  Serial.print(Joystick.isPressed(JoyDownLong) ? "1" : "0");
  Serial.print(" LeftLong: ");
  Serial.print(Joystick.isPressed(JoyLeftLong) ? "1" : "0");
  Serial.print(" RightLong: ");
  Serial.print(Joystick.isPressed(JoyRightLong) ? "1" : "0");
  Serial.print(" CenterLong: ");
  Serial.println(Joystick.isPressed(JoyCenterLong) ? "1" : "0");

  delay(150);
}
