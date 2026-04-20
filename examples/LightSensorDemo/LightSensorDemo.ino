#include <ABOT.h>

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  LightSensor.begin();
  Serial.println("Light sensor example");
}

void loop() {
  ABOT.update();
  Serial.print("Light percent: ");
  Serial.println(LightSensor.percent());
  delay(200);
}
