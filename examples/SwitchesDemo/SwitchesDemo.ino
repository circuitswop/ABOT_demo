#include <ABOT.h>

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  Switches.begin();
  Serial.println("Switches example");
}

void loop() {
  ABOT.update();

  Serial.print("SW0: ");
  Serial.print(Switches.get(0) ? "1" : "0");
  Serial.print("  SW1: ");
  Serial.print(Switches.get(1) ? "1" : "0");
  Serial.print("  SW2: ");
  Serial.print(Switches.get(2) ? "1" : "0");
  Serial.print("  SW3: ");
  Serial.println(Switches.get(3) ? "1" : "0");

  delay(200);
}
