#include <ABOT.h>

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  Potentiometer.begin();
  Serial.println("Potentiometer example");
}

void loop() {
  ABOT.update();
  Serial.print("Potentiometer percent: ");
  Serial.println(Potentiometer.percent());
  delay(200);
}
