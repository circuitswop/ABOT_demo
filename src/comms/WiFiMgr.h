#pragma once

class WiFiMgr {
public:
  void beginOff();
  bool startAP(const char* ssid, const char* password);
  void stop();
  bool isAPEnabled() const;

private:
  bool apEnabled = false;
};
