#include <ABOT.h>

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  GPS.begin();
  Serial.println("GPS example");
}

void loop() {
  ABOT.update();

  bool available = GPS.available();
  GPSFix fix = GPS.getFix();

  Serial.print("Available: ");
  Serial.print(available ? "YES" : "NO");
  Serial.print("  Fix: ");
  Serial.print(fix.valid ? "YES" : "NO");
  Serial.print("  Lat: ");
  Serial.print(fix.lat, 6);
  Serial.print("  Lon: ");
  Serial.print(fix.lon, 6);
  Serial.print("  AltitudeM: ");
  Serial.print(fix.altitude, 2);
  Serial.print("  RTC: ");
  if (fix.dateTimeValid) {
    Serial.print(fix.year);
    Serial.print("-");
    Serial.print(fix.month);
    Serial.print("-");
    Serial.print(fix.day);
    Serial.print(" ");
    Serial.print(fix.hour);
    Serial.print(":");
    Serial.print(fix.minute);
    Serial.print(":");
    Serial.print(fix.second);
  } else {
    Serial.print("NO TIME");
  }
  Serial.println();

  delay(500);
}
