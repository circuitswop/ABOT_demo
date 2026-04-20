#include "GPS.h"

#include <TinyGPSPlus.h>
#include <HardwareSerial.h>

#include "../core/Pins.h"

namespace {
TinyGPSPlus s_gps;
HardwareSerial s_gpsUart(1);
GPSFix s_lastFix = {false, 0.0f, 0.0f, 0.0f};

void pumpGps() {
  while (s_gpsUart.available()) {
    s_gps.encode(s_gpsUart.read());
  }

  if (s_gps.location.isValid()) {
    s_lastFix.valid = true;
    s_lastFix.lat = (float)s_gps.location.lat();
    s_lastFix.lon = (float)s_gps.location.lng();
    s_lastFix.altitude = s_gps.altitude.isValid() ? (float)s_gps.altitude.meters() : 0.0f;
  }

  if (s_gps.date.isValid() && s_gps.time.isValid()) {
    s_lastFix.dateTimeValid = true;
    s_lastFix.year = s_gps.date.year();
    s_lastFix.month = s_gps.date.month();
    s_lastFix.day = s_gps.date.day();
    s_lastFix.hour = s_gps.time.hour();
    s_lastFix.minute = s_gps.time.minute();
    s_lastFix.second = s_gps.time.second();
  }
}
}  // namespace

void GPSDevice::begin() {
  s_gpsUart.begin(9600, SERIAL_8N1, ABOTInternal::GPS_RX, ABOTInternal::GPS_TX);
  pumpGps();
}

bool GPSDevice::available() const {
  pumpGps();
  return s_lastFix.valid;
}

GPSFix GPSDevice::getFix() {
  pumpGps();
  return s_lastFix;
}
