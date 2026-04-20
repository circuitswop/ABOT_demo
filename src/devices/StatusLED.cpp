#include "StatusLED.h"

#include <Arduino.h>

namespace {

#ifndef LED_BUILTIN
constexpr int kStatusLedPin = 2;
#else
constexpr int kStatusLedPin = LED_BUILTIN;
#endif

}

void StatusLEDDevice::begin() {
  pinMode(kStatusLedPin, OUTPUT);
  off();
}

void StatusLEDDevice::on() {
  set(true);
}

void StatusLEDDevice::off() {
  set(false);
}

void StatusLEDDevice::set(bool on) {
  state = on;
  digitalWrite(kStatusLedPin, state ? HIGH : LOW);
}

void StatusLEDDevice::toggle() {
  set(!state);
}

bool StatusLEDDevice::isOn() const {
  return state;
}
