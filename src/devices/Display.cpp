#include "Display.h"

#include "../core/HAL.h"
#include "circuitswop_128x64.h"
#include "warning_ui.h"

using ABOTInternal::HAL;

void DisplayDevice::begin() {
  showStartupScreens();
}

void DisplayDevice::clear() {
  HAL::display().clearDisplay();
}

void DisplayDevice::setCursor(int x, int y) {
  HAL::display().setCursor(x, y);
}

void DisplayDevice::print(const String& text) {
  HAL::display().print(text);
}

void DisplayDevice::print(int value) {
  HAL::display().print(value);
}

void DisplayDevice::print(float value, int decimals) {
  HAL::display().print(value, decimals);
}

void DisplayDevice::setTextSize(uint8_t size) {
  HAL::display().setTextSize(size);
}

void DisplayDevice::setTextColor(uint16_t color) {
  HAL::display().setTextColor(color);
}

void DisplayDevice::setTextWrap(bool enable) {
  HAL::display().setTextWrap(enable);
}

void DisplayDevice::drawPixel(int x, int y, uint16_t color) {
  HAL::display().drawPixel(x, y, color);
}

void DisplayDevice::drawLine(int x0, int y0, int x1, int y1, uint16_t color) {
  HAL::display().drawLine(x0, y0, x1, y1, color);
}

void DisplayDevice::drawTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t color) {
  HAL::display().drawTriangle(x0, y0, x1, y1, x2, y2, color);
}

void DisplayDevice::fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t color) {
  HAL::display().fillTriangle(x0, y0, x1, y1, x2, y2, color);
}

void DisplayDevice::drawRect(int x, int y, int w, int h, uint16_t color) {
  HAL::display().drawRect(x, y, w, h, color);
}

void DisplayDevice::fillRect(int x, int y, int w, int h, uint16_t color) {
  HAL::display().fillRect(x, y, w, h, color);
}

void DisplayDevice::drawCircle(int x, int y, int r, uint16_t color) {
  HAL::display().drawCircle(x, y, r, color);
}

void DisplayDevice::fillCircle(int x, int y, int r, uint16_t color) {
  HAL::display().fillCircle(x, y, r, color);
}

void DisplayDevice::drawBitmap(int x, int y, const uint8_t* bitmap, int w, int h, uint16_t color) {
  HAL::display().drawBitmap(x, y, bitmap, w, h, color);
}

void DisplayDevice::display() {
  HAL::display().display();
}

void DisplayDevice::showStartupScreens() {
  HAL::display().clearDisplay();
  HAL::display().drawBitmap(0, 0, circuitswop_128x64, CIRCUITSWOP_WIDTH, CIRCUITSWOP_HEIGHT, 1);
  HAL::display().display();
  delay(3000);
  unsigned long warning_time = millis();
  while(millis() - warning_time < 3000){
    static bool warn_flash=false; static uint32_t last=0;
    if(millis()-last>500){ last=millis(); warn_flash=!warn_flash; }
    WarningUI::draw(HAL::display(), warn_flash);
  }
}
