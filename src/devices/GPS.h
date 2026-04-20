#pragma once

struct GPSFix {
  bool valid;
  float lat;
  float lon;
  float altitude;
  bool dateTimeValid;
  int year;
  int month;
  int day;
  int hour;
  int minute;
  int second;
};

class GPSDevice {
public:
  void begin();
  bool available() const;
  GPSFix getFix();
};
