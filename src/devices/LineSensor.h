#pragma once

class LineSensorDevice {
public:
  void begin();
  int readPosition(); // -100..100
  bool onLine();
  void readRaw(bool out[4]);
  void readAnalog(int out[4]);
};
