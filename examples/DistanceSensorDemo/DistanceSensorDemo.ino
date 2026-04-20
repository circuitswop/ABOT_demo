#include <ABOT.h>

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  DistanceSensor.begin();
  Serial.println("Distance sensor example");
}

void loop() {
  ABOT.update();
  int rangeMm = DistanceSensor.getRange();
  bool obstacle = DistanceSensor.isObstacle(200);
  Serial.print("Range(mm): ");
  Serial.print(rangeMm);
  Serial.print("  Obstacle<200mm: ");
  Serial.println(obstacle ? "YES" : "NO");
  delay(250);
}
