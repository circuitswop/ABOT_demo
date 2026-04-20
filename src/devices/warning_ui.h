#pragma once
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

namespace WarningUI {

  static constexpr int TRI_X = 8;
  static constexpr int TRI_Y = 8;
  static constexpr int TRI_W = 48;
  static constexpr int TRI_H = 48;

  static const char* DEFAULT_LINES[5] = {
    "DON'T",
    "LEAVE",
    "UNATTENDED",
    "WHILE",
    "CHARGING"
  };

  inline void printBold(Adafruit_SSD1306& d, const char* s, uint8_t size) {
    int16_t x = d.getCursorX();
    int16_t y = d.getCursorY();
    d.setTextSize(size);
    d.print(s);
    d.setCursor(x + 1, y);
    d.print(s);
  }

  inline uint16_t textWidth1(Adafruit_SSD1306& d, const char* s) {
    int16_t bx, by; uint16_t bw, bh;
    d.setTextSize(1);
    d.getTextBounds(s, 0, 0, &bx, &by, &bw, &bh);
    return bw;
  }

  inline uint16_t textHeight1(Adafruit_SSD1306& d) {
    int16_t bx, by; uint16_t bw, bh;
    d.setTextSize(1);
    d.getTextBounds("Ag", 0, 0, &bx, &by, &bw, &bh);
    return bh;
  }

  inline uint8_t bestSizeForFiveLines(Adafruit_SSD1306& d, int areaW, int areaH, int lineGap, const char* lines[5]) {
    uint16_t h1 = textHeight1(d);
    uint16_t maxW1 = 0;
    for (int i = 0; i < 5; ++i) maxW1 = (uint16_t)max((uint16_t)maxW1, textWidth1(d, lines[i]));
    for (uint8_t s = 8; s >= 1; --s) {
      uint32_t totalH = (uint32_t)h1 * s * 5 + (uint32_t)lineGap * 4;
      uint32_t needW  = (uint32_t)maxW1 * s;
      if (needW <= (uint32_t)areaW && totalH <= (uint32_t)areaH) return s;
      if (s == 1) break;
    }
    return 1;
  }

  inline void drawTriangle(Adafruit_SSD1306& d, int x=TRI_X, int y=TRI_Y, int w=TRI_W, int h=TRI_H) {
    int x1 = x + w/2, y1 = y, x2 = x, y2 = y + h, x3 = x + w, y3 = y + h;
    d.fillTriangle(x1,y1,x2,y2,x3,y3,1);
    d.fillTriangle(x1,y1+5,x2+5,y2-5,x3-5,y3-5,0);
    int cx = x1;
    d.fillRect(cx-3, y+16, 6, 15, 1);
    d.fillRect(cx-3, y+34, 6, 6, 1);
  }

  inline void drawWarningText(Adafruit_SSD1306& d, bool flash=false, const char* lines[5]=DEFAULT_LINES) {
    const int gap   = 6;
    const int areaX = TRI_X + TRI_W + gap;
    const int areaW = 128 - areaX - 4;
    const int areaY = 0;
    const int areaH = 64;
    const int lineGap = 2;

    d.setTextWrap(false);
    d.setTextColor(SSD1306_WHITE);
    uint8_t ts = bestSizeForFiveLines(d, areaW, areaH, lineGap, lines);

    int16_t bx, by; uint16_t bw, bh;
    d.setTextSize(1);
    d.getTextBounds("Ag", 0, 0, &bx, &by, &bw, &bh);
    int lineH = bh * ts;

    int totalH = lineH * 5 + lineGap * 4;
    int y = areaY + (areaH - totalH)/2;

    for (int i=0; i<5; ++i) {
      d.setCursor(areaX, y);
      if (i == 2) {
        d.setTextSize(ts);
        d.print(lines[i]);
      } else {
        printBold(d, lines[i], ts);
      }
      y += lineH + lineGap;
    }

    if (flash) {
      d.drawRect(0, 0, 128, 64, 1);
      d.drawRect(1, 1, 126, 62, 1);
    }
  }

  inline void draw(Adafruit_SSD1306& d, bool flash=false, const char* lines[5]=DEFAULT_LINES) {
    d.clearDisplay();
    d.invertDisplay(false);
    drawTriangle(d);
    drawWarningText(d, flash, lines);
    d.display();
  }

} // namespace WarningUI
