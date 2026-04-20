#include <ABOT.h>

static unsigned long lastChange = 0;
static int phase = 0;

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  RGB.begin();
  Serial.println("RGB example");
}

void loop() {
  ABOT.update();
  unsigned long now = millis();
  if (now - lastChange < 1000) return;
  lastChange = now;

  if (phase == 0) {
    RGB.setColor(255, 0, 0);
    Serial.println("RGB setColor(255,0,0)");
  } else if (phase == 1) {
    RGB.setColor(0, 255, 0);
    Serial.println("RGB setColor(0,255,0)");
  } else if (phase == 2) {
    RGB.setColor(0, 0, 255);
    Serial.println("RGB setColor(0,0,255)");
  } else {
    RGB.off();
    Serial.println("RGB off()");
  }

  phase = (phase + 1) % 4;
}
