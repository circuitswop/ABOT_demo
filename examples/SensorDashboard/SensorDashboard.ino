#include <ABOT.h>

void setup() {
  ABOT.begin();
}

void loop() {
  ABOT.update();
  int r, p, y;
  IMU.getEuler(r, p, y);
  Display.clear();
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  Display.setCursor(0, 0);
  Display.print("B:");
  Display.print(Battery.voltage(), 1);
  Display.print("V ");
  Display.print(Battery.percent());
  Display.print("%");
  Display.setCursor(0, 10);
  Display.print("D:");
  Display.print(DistanceSensor.getRange());
  Display.print("mm");
  Display.setCursor(0, 20);
  Display.print("R:");
  Display.print(r);
  Display.print(" P:");
  Display.print(p);
  Display.print(" Y:");
  Display.print(y);
  Display.display();
}
