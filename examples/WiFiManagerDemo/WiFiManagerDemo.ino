#include <ABOT.h>

static unsigned long lastChange = 0;
static bool running = false;

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  Serial.println("WiFiManager example");
}

void loop() {
  ABOT.update();
  unsigned long now = millis();
  if (now - lastChange < 3000) return;
  lastChange = now;

  if (!running) {
    bool ok = WiFiManager.startAP("ABOT-DEMO", "abot1234");
    running = ok;
    Serial.print("startAP: ");
    Serial.print(ok ? "YES" : "NO");
    Serial.print("  isAPEnabled: ");
    Serial.println(WiFiManager.isAPEnabled() ? "YES" : "NO");
  } else {
    WiFiManager.stop();
    running = false;
    Serial.print("stop()  isAPEnabled: ");
    Serial.println(WiFiManager.isAPEnabled() ? "YES" : "NO");
  }
}
