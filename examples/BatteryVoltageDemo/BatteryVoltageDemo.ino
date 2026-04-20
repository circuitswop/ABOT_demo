#include <ABOT.h>

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  Battery.begin();
  Serial.println("Battery voltage example");
}

void loop() {
  ABOT.update();
  Battery.update();

  Serial.print("Voltage: ");
  Serial.print(Battery.voltage(), 2);
  Serial.print("V  Percent: ");
  Serial.print(Battery.percent());
  Serial.print("%  Low: ");
  Serial.println(Battery.isLow() ? "YES" : "NO");

  delay(500);
}
