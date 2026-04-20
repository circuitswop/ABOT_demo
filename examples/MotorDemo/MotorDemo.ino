#include <ABOT.h>

static unsigned long lastChange = 0;
static int phase = 0;

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  Motor.begin();
  Serial.println("Motor example");
}

void loop() {
  ABOT.update();
  unsigned long now = millis();
  if (now - lastChange >= 1500) {
    lastChange = now;
    phase = (phase + 1) % 3;
    if (phase == 0) {
      Motor.setSpeed(60, 60);
      Serial.println("Motor forward");
    } else if (phase == 1) {
      Motor.setSpeed(-60, -60);
      Serial.println("Motor reverse");
    } else {
      Motor.stop();
      Serial.println("Motor stop");
    }
  }
}
