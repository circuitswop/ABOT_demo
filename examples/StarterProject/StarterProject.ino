#include <ABOT.h>

static unsigned long lastBlinkMs = 0;
static unsigned long lastPrintMs = 0;

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  StatusLED.off();
  Serial.println("ABOT starter project");
}

void loop() {
  ABOT.update();
  Battery.update();

  unsigned long now = millis();

  if (now - lastBlinkMs >= 500) {
    lastBlinkMs = now;
    StatusLED.toggle();
  }

  if (now - lastPrintMs >= 1000) {
    lastPrintMs = now;

    Serial.print("Battery: ");
    Serial.print(Battery.voltage(), 2);
    Serial.print("V  ");
    Serial.print(Battery.percent());
    Serial.println("%");

    Display.clear();
    Display.setTextSize(1);
    Display.setTextColor(DisplayWhite);
    Display.setCursor(0, 0);
    Display.print("ABOT Starter");
    Display.setCursor(0, 16);
    Display.print("Battery:");
    Display.setCursor(0, 28);
    Display.print(Battery.voltage(), 2);
    Display.print("V");
    Display.display();
  }
}
