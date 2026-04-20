#pragma once

#include <Arduino.h>
#include <FS.h>

class AudioDevice {
public:
  void begin();
  void update();
  void play(const String& filename);
  void record(const String& filename);
  void stop();
  bool isPlaying() const;
  bool isRecording() const;
  void setVolume(int percent);
  int getVolume() const;
  void pause(bool enable);
  int inputLevel() const;
  int inputPeak() const;
  unsigned long recordingDurationMs() const;

private:
  static void audioTask(void* param);
  bool ensureMicActive(bool forRecording);
  void disableMic();
  void startRecordingNow(const String& filename);
  void stopRecordingNow();
  void captureMicChunk(bool writeToFile);
  void writeWavHeader(File& file, uint32_t dataSize);

  volatile bool requestNew = false;
  volatile bool requestRecord = false;
  volatile bool paused = false;
  bool playing = false;
  bool recording = false;
  bool micInitDone = false;
  bool micChannelRight = false;
  int volumePercent = 50;
  int micLevel = 0;
  int micPeak = 100;
  float micSmoothed = 0.0f;
  unsigned long lastSignalMs = 0;
  unsigned long lastMicReadMs = 0;
  unsigned long recordStartMs = 0;
  String requestedTrack;
  String requestedRecordFile;
  TaskHandle_t taskHandle = NULL;
};
