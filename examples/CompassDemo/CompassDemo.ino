#include <ABOT.h>

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  Compass.begin();
  Serial.println("Compass example");
}

void loop() {
  ABOT.update();

  int16_t x = 0;
  int16_t y = 0;
  int16_t z = 0;
  bool available = Compass.available();
  bool ok = available && Compass.readRaw(x, y, z);

  Serial.print("Available: ");
  Serial.print(available ? "YES" : "NO");
  Serial.print("  Raw: ");
  Serial.print(x);
  Serial.print(",");
  Serial.print(y);
  Serial.print(",");
  Serial.print(z);
  Serial.print("  ReadOK: ");
  Serial.print(ok ? "YES" : "NO");
  Serial.print("  HeadingDeg: ");
  Serial.println(Compass.headingDeg(), 1);

  delay(300);
}
