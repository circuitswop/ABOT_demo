#include <ABOT.h>

static unsigned long lastToggle = 0;

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  StatusLED.off();
  Serial.println("Status LED example");
}

void loop() {
  ABOT.update();
  unsigned long now = millis();
  if (now - lastToggle >= 500) {
    lastToggle = now;
    StatusLED.toggle();
    Serial.println(StatusLED.isOn() ? "LED ON" : "LED OFF");
  }
}
