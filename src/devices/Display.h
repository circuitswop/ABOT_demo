#pragma once

#include <Arduino.h>

enum DisplayColor {
  DisplayBlack = 0,
  DisplayWhite = 1
};

class DisplayDevice {
public:
  void begin();
  void clear();
  void setCursor(int x, int y);
  void print(const String& text);
  void print(int value);
  void print(float value, int decimals = 2);
  void setTextSize(uint8_t size);
  void setTextColor(uint16_t color);
  void setTextWrap(bool enable);
  void drawPixel(int x, int y, uint16_t color);
  void drawLine(int x0, int y0, int x1, int y1, uint16_t color);
  void drawTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t color);
  void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t color);
  void drawRect(int x, int y, int w, int h, uint16_t color);
  void fillRect(int x, int y, int w, int h, uint16_t color);
  void drawCircle(int x, int y, int r, uint16_t color);
  void fillCircle(int x, int y, int r, uint16_t color);
  void drawBitmap(int x, int y, const uint8_t* bitmap, int w, int h, uint16_t color);
  void display();

private:
  void showStartupScreens();
};
