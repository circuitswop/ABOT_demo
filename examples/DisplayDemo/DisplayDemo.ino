#include <ABOT.h>

static unsigned long lastPageChange = 0;
static int page = 0;

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  Display.begin();
  Serial.println("Display example");
}

void loop() {
  ABOT.update();
  unsigned long now = millis();
  if (now - lastPageChange >= 2000) {
    lastPageChange = now;
    page = (page + 1) % 3;
  }

  Display.clear();
  Display.setTextWrap(false);
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  if (page == 0) {
    Display.setCursor(0, 0);
    Display.print("Display text");
    Display.setCursor(0, 12);
    Display.print("Int:");
    Display.print(123);
    Display.setCursor(50, 12);
    Display.print("F:");
    Display.print(3.14f, 2);
    Display.setCursor(0, 28);
    Display.setTextSize(2);
    Display.print("ABOT");
    Display.setTextSize(1);
  } else if (page == 1) {
    Display.setCursor(0, 0);
    Display.print("Display shapes");
    Display.drawPixel(120, 2, DisplayWhite);
    Display.drawLine(0, 12, 127, 12, DisplayWhite);
    Display.drawTriangle(2, 18, 20, 34, 38, 18, DisplayWhite);
    Display.fillTriangle(44, 18, 62, 34, 80, 18, DisplayWhite);
    Display.drawRect(86, 18, 20, 14, DisplayWhite);
    Display.fillRect(108, 18, 16, 14, DisplayWhite);
    Display.drawCircle(20, 50, 10, DisplayWhite);
    Display.fillCircle(52, 50, 8, DisplayWhite);
  } else {
    Display.setCursor(0, 0);
    Display.print("Display graph");
    for (int x = 0; x < 128; x += 4) {
      int y = 34 + ((x / 4) % 2 == 0 ? 8 : -8);
      Display.drawPixel(x, y, DisplayWhite);
    }
    Display.drawLine(0, 52, 127, 52, DisplayWhite);
    Display.drawRect(4, 56, 20, 6, DisplayWhite);
    Display.fillRect(28, 56, 24, 6, DisplayWhite);
  }
  Display.display();
}
