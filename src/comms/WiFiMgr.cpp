#include "WiFiMgr.h"

void WiFiMgr::beginOff() {
  apEnabled = false;
}

bool WiFiMgr::startAP(const char* ssid, const char* password) {
  (void)ssid;
  (void)password;
  apEnabled = true;
  return apEnabled;
}

void WiFiMgr::stop() {
  apEnabled = false;
}

bool WiFiMgr::isAPEnabled() const {
  return apEnabled;
}
