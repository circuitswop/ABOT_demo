#include "Audio.h"

#include <SD.h>
#include <string.h>
#include <driver/i2s.h>

#include "../core/HAL.h"
#include "../core/Pins.h"

using ABOTInternal::HAL;

namespace {

constexpr uint32_t kMicSampleRate = 16000;
constexpr gpio_num_t kMicDataIn = GPIO_NUM_32;
constexpr int kMicChunkSamples = 256;
static int32_t s_micSamples[kMicChunkSamples];
static File s_recordFile;
static uint32_t s_dataBytesWritten = 0;

} // namespace

void AudioDevice::begin() {
  if (taskHandle == NULL) {
    xTaskCreatePinnedToCore(audioTask, "AudioTask", 8192, this, 1, &taskHandle, 0);
  }
}

void AudioDevice::update() {
  if (requestRecord && !playing && !recording) {
    requestRecord = false;
    startRecordingNow(requestedRecordFile);
  }

  if (recording) {
    captureMicChunk(true);
  } else if (!playing) {
    if (ensureMicActive(false)) {
      captureMicChunk(false);
    }
  } else if (micInitDone) {
    disableMic();
  }
}

void AudioDevice::play(const String& filename) {
  if (recording) {
    stopRecordingNow();
  }
  requestRecord = false;
  disableMic();
  requestedTrack = filename;
  requestNew = true;
  paused = false;
}

void AudioDevice::record(const String& filename) {
  requestedRecordFile = filename;
  requestedTrack = "";
  requestNew = true;
  paused = false;
  requestRecord = true;
}

void AudioDevice::stop() {
  if (recording) {
    stopRecordingNow();
  }
  requestedTrack = "";
  requestNew = true;
  requestRecord = false;
  paused = false;
}

bool AudioDevice::isPlaying() const {
  return playing;
}

bool AudioDevice::isRecording() const {
  return recording;
}

void AudioDevice::setVolume(int percent) {
  volumePercent = constrain(percent, 0, 100);
}

int AudioDevice::getVolume() const {
  return volumePercent;
}

void AudioDevice::pause(bool enable) {
  paused = enable;
}

int AudioDevice::inputLevel() const {
  return micLevel;
}

int AudioDevice::inputPeak() const {
  return micPeak;
}

unsigned long AudioDevice::recordingDurationMs() const {
  if (!recording) return 0;
  return millis() - recordStartMs;
}

bool AudioDevice::ensureMicActive(bool forRecording) {
  if (micInitDone) return true;

  i2s_driver_uninstall(I2S_NUM_0);

  i2s_config_t config = {
      .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
      .sample_rate = kMicSampleRate,
      .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
      .channel_format = micChannelRight ? I2S_CHANNEL_FMT_ONLY_RIGHT : I2S_CHANNEL_FMT_ONLY_LEFT,
      .communication_format = I2S_COMM_FORMAT_STAND_I2S,
      .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
      .dma_buf_count = 8,
      .dma_buf_len = 64,
      .use_apll = false,
      .tx_desc_auto_clear = false,
      .fixed_mclk = 0};

  i2s_pin_config_t pinConfig = {
      .bck_io_num = ABOTInternal::I2S_BCLK,
      .ws_io_num = ABOTInternal::I2S_LRCK,
      .data_out_num = I2S_PIN_NO_CHANGE,
      .data_in_num = kMicDataIn};

  if (i2s_driver_install(I2S_NUM_0, &config, 0, NULL) != ESP_OK) return false;
  if (i2s_set_pin(I2S_NUM_0, &pinConfig) != ESP_OK) return false;
  if (i2s_set_clk(I2S_NUM_0, kMicSampleRate, I2S_BITS_PER_SAMPLE_32BIT, I2S_CHANNEL_MONO) != ESP_OK) return false;

  i2s_start(I2S_NUM_0);
  i2s_zero_dma_buffer(I2S_NUM_0);
  micInitDone = true;
  micLevel = 0;
  micPeak = 100;
  micSmoothed = 0.0f;
  lastMicReadMs = millis();
  lastSignalMs = millis();
  if (forRecording) {
    recordStartMs = millis();
  }
  return true;
}

void AudioDevice::disableMic() {
  if (!micInitDone) return;
  i2s_stop(I2S_NUM_0);
  i2s_driver_uninstall(I2S_NUM_0);
  micInitDone = false;
}

void AudioDevice::writeWavHeader(File& file, uint32_t dataSize) {
  const uint16_t audioFormat = 1;
  const uint16_t channels = 1;
  const uint16_t bitsPerSample = 16;
  const uint32_t byteRate = kMicSampleRate * channels * bitsPerSample / 8;
  const uint16_t blockAlign = channels * bitsPerSample / 8;
  const uint32_t riffSize = 36 + dataSize;
  uint8_t header[44];

  memcpy(header + 0, "RIFF", 4);
  header[4] = riffSize & 0xFF;
  header[5] = (riffSize >> 8) & 0xFF;
  header[6] = (riffSize >> 16) & 0xFF;
  header[7] = (riffSize >> 24) & 0xFF;
  memcpy(header + 8, "WAVE", 4);
  memcpy(header + 12, "fmt ", 4);
  header[16] = 16;
  header[17] = 0;
  header[18] = 0;
  header[19] = 0;
  header[20] = audioFormat & 0xFF;
  header[21] = (audioFormat >> 8) & 0xFF;
  header[22] = channels & 0xFF;
  header[23] = (channels >> 8) & 0xFF;
  header[24] = kMicSampleRate & 0xFF;
  header[25] = (kMicSampleRate >> 8) & 0xFF;
  header[26] = (kMicSampleRate >> 16) & 0xFF;
  header[27] = (kMicSampleRate >> 24) & 0xFF;
  header[28] = byteRate & 0xFF;
  header[29] = (byteRate >> 8) & 0xFF;
  header[30] = (byteRate >> 16) & 0xFF;
  header[31] = (byteRate >> 24) & 0xFF;
  header[32] = blockAlign & 0xFF;
  header[33] = (blockAlign >> 8) & 0xFF;
  header[34] = bitsPerSample & 0xFF;
  header[35] = (bitsPerSample >> 8) & 0xFF;
  memcpy(header + 36, "data", 4);
  header[40] = dataSize & 0xFF;
  header[41] = (dataSize >> 8) & 0xFF;
  header[42] = (dataSize >> 16) & 0xFF;
  header[43] = (dataSize >> 24) & 0xFF;

  file.seek(0);
  file.write(header, sizeof(header));
}

void AudioDevice::startRecordingNow(const String& filename) {
  if (filename.length() == 0) return;
  if (!HAL::sdBegin()) return;

  String dir = filename;
  int slashPos = dir.lastIndexOf('/');
  if (slashPos > 0) {
    dir = dir.substring(0, slashPos);
    if (!SD.exists(dir.c_str())) {
      SD.mkdir(dir.c_str());
    }
  }

  if (SD.exists(filename.c_str())) {
    SD.remove(filename.c_str());
  }

  if (!ensureMicActive(true)) return;

  if (s_recordFile) {
    s_recordFile.close();
  }

  s_recordFile = SD.open(filename.c_str(), FILE_WRITE);
  if (!s_recordFile) return;

  writeWavHeader(s_recordFile, 0);
  s_dataBytesWritten = 0;
  recordStartMs = millis();
  recording = true;
}

void AudioDevice::stopRecordingNow() {
  if (s_recordFile) {
    writeWavHeader(s_recordFile, s_dataBytesWritten);
    s_recordFile.flush();
    s_recordFile.close();
  }
  recording = false;
}

void AudioDevice::captureMicChunk(bool writeToFile) {
  if (!micInitDone) return;
  unsigned long now = millis();
  if (now - lastMicReadMs < 20) return;
  lastMicReadMs = now;

  size_t bytesRead = 0;
  if (i2s_read(I2S_NUM_0, s_micSamples, sizeof(s_micSamples), &bytesRead, pdMS_TO_TICKS(10)) != ESP_OK) {
    return;
  }

  const int sampleCount = bytesRead / 4;
  if (sampleCount <= 0) return;

  int16_t pcm[kMicChunkSamples];
  long sum = 0;
  for (int i = 0; i < sampleCount; i++) {
    int32_t sample = s_micSamples[i] >> 14;
    if (sample > 32767) sample = 32767;
    if (sample < -32768) sample = -32768;
    pcm[i] = (int16_t)sample;
    sum += abs((int)pcm[i]);
  }

  const int volume = (int)(sum / sampleCount);
  micSmoothed = 0.8f * micSmoothed + 0.2f * volume;
  micLevel = (int)micSmoothed;
  if (micLevel > 2) lastSignalMs = now;
  if (micLevel > micPeak) micPeak = micLevel;
  else if (micPeak > 50) micPeak -= 2;

  if (writeToFile && s_recordFile) {
    const size_t writeBytes = (size_t)sampleCount * sizeof(int16_t);
    s_recordFile.write((const uint8_t*)pcm, writeBytes);
    s_dataBytesWritten += (uint32_t)writeBytes;
  } else if (now - lastSignalMs > 2000) {
    micChannelRight = !micChannelRight;
    disableMic();
    ensureMicActive(false);
  }
}

void AudioDevice::audioTask(void* param) {
  AudioDevice* self = static_cast<AudioDevice*>(param);
  while (true) {
    if (self->requestNew) {
      self->requestNew = false;
      if (self->requestedTrack.length() > 0) {
        self->playing = true;
        HAL::streamWav(self->requestedTrack.c_str(), &self->requestNew, &self->paused, &self->volumePercent);
        self->playing = false;
        self->paused = false;
      }
    }
    vTaskDelay(1);
  }
}
