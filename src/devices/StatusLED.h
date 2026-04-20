#pragma once

class StatusLEDDevice {
public:
  void begin();
  void on();
  void off();
  void set(bool on);
  void toggle();
  bool isOn() const;

private:
  bool state = false;
};
