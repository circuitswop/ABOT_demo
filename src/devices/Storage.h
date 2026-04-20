#pragma once

#include <Arduino.h>
#include <vector>

class StorageDevice {
public:
  void begin();
  bool available() const;
  std::vector<String> listWavFiles(const char* dirPath);
};
