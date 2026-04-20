#include <ABOT.h>

void setup() {
  ABOT.begin();
}

void loop() {
  ABOT.update();
  int dist = DistanceSensor.getRange();
  if (DistanceSensor.isObstacle(200)) {
    Motor.setSpeed(-40, -40);
    delay(200);
    Motor.setSpeed(40, -40);
    delay(200);
  } else {
    Motor.setSpeed(60, 60);
  }

  Display.clear();
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  Display.setCursor(0, 0);
  Display.print("Obstacle:");
  Display.print(dist);
  Display.print("mm");
  Display.display();
}
