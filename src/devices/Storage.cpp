#include "Storage.h"

#include "../core/HAL.h"

using ABOTInternal::HAL;

void StorageDevice::begin() {
  HAL::sdBegin();
}

bool StorageDevice::available() const {
  return HAL::sdBegin();
}

std::vector<String> StorageDevice::listWavFiles(const char* dirPath) {
  return HAL::listWavFiles(dirPath);
}
