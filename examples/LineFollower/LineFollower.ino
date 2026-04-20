#include <ABOT.h>

static int clamp100(int v) {
  if (v < -100) return -100;
  if (v > 100) return 100;
  return v;
}

void setup() {
  ABOT.begin();
}

void loop() {
  ABOT.update();
  int pos = LineSensor.readPosition();
  int base = 60;
  int turn = map(pos, -100, 100, -40, 40);
  Motor.setSpeed(clamp100(base - turn), clamp100(base + turn));

  Display.clear();
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  Display.setCursor(0, 0);
  Display.print("Line:");
  Display.print(pos);
  Display.display();
}
