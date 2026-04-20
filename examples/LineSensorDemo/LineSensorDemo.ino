#include <ABOT.h>

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  LineSensor.begin();
  Serial.println("Line sensor example");
}

void loop() {
  ABOT.update();
  int pos = LineSensor.readPosition();
  bool onLine = LineSensor.onLine();
  bool raw[4] = {false, false, false, false};
  int analog[4] = {0, 0, 0, 0};
  LineSensor.readRaw(raw);
  LineSensor.readAnalog(analog);

  Serial.print("Pos: ");
  Serial.print(pos);
  Serial.print("  OnLine: ");
  Serial.print(onLine ? "YES" : "NO");
  Serial.print("  Raw: ");
  for (int i = 0; i < 4; i++) Serial.print(raw[i] ? "1" : "0");
  Serial.print("  Analog: ");
  for (int i = 0; i < 4; i++) {
    Serial.print(analog[i]);
    if (i < 3) Serial.print(",");
  }
  Serial.println();
  delay(300);
}
