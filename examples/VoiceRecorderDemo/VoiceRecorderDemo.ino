#include <ABOT.h>
#include <vector>

namespace {

constexpr const char* kRecordPath = "/Recordings/voice.wav";
constexpr int kLevelBarWidth = 80;

unsigned long s_playbackStartedMs = 0;
String s_status = "Ready";
int s_volume = 60;

bool recordingExists() {
  std::vector<String> files = Storage.listWavFiles("/Recordings");
  for (size_t i = 0; i < files.size(); i++) {
    if (files[i] == "voice.wav") return true;
  }
  return false;
}

void drawBar(int x, int y, int w, int h, int value, int peak) {
  Display.drawRect(x, y, w, h, DisplayWhite);
  int fill = map(constrain(value, 0, peak), 0, peak, 0, w - 2);
  if (fill > 0) {
    Display.fillRect(x + 1, y + 1, fill, h - 2, DisplayWhite);
  }
}

void drawUi() {
  int peak = Audio.inputPeak();
  if (peak < 50) peak = 50;

  Display.clear();
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  Display.setTextWrap(false);
  Display.setCursor(0, 0);
  Display.print("Voice Recorder");

  Display.setCursor(0, 10);
  Display.print("State:");
  if (Audio.isRecording()) Display.print("REC");
  else if (Audio.isPlaying()) Display.print("PLAY");
  else Display.print("IDLE");

  Display.setCursor(70, 10);
  Display.print("Vol:");
  Display.print(s_volume);

  Display.setCursor(0, 20);
  Display.print(s_status);

  Display.setCursor(0, 30);
  Display.print("File:");
  Display.print(recordingExists() ? "voice.wav" : "none");

  Display.setCursor(0, 40);
  if (Audio.isRecording()) {
    Display.print("Sec:");
    Display.print((int)(Audio.recordingDurationMs() / 1000));
  } else {
    Display.print("Lvl:");
    Display.print(Audio.inputLevel());
  }

  drawBar(42, 40, kLevelBarWidth, 10, Audio.inputLevel(), peak);

  Display.setCursor(0, 54);
  Display.print("C:rec  R:play  U/D:vol");
  Display.display();
}

void handleControls() {
  JoystickAction action = Joystick.action();
  if (action == JoyUp) {
    s_volume += 5;
    if (s_volume > 100) s_volume = 100;
    Audio.setVolume(s_volume);
    s_status = "Volume up";
  } else if (action == JoyDown) {
    s_volume -= 5;
    if (s_volume < 0) s_volume = 0;
    Audio.setVolume(s_volume);
    s_status = "Volume down";
  } else if (action == JoyCenter) {
    if (Audio.isRecording()) {
      Audio.stop();
      s_status = "Saved voice.wav";
    } else if (!Audio.isPlaying()) {
      Audio.record(kRecordPath);
      s_status = "Recording";
    }
  } else if (action == JoyRight) {
    if (Audio.isPlaying()) {
      Audio.stop();
      s_status = "Playback stopped";
    } else if (!Audio.isRecording()) {
      if (recordingExists()) {
        Audio.play(kRecordPath);
        s_playbackStartedMs = millis();
        s_status = "Playing";
      } else {
        s_status = "No recording";
      }
    }
  }
}

} // namespace

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  Storage.begin();
  Audio.begin();
  Audio.setVolume(s_volume);
  s_status = recordingExists() ? "Ready: file found" : "Ready";
}

void loop() {
  ABOT.update();
  Audio.update();
  handleControls();

  if (!Audio.isPlaying() && !Audio.isRecording() && s_playbackStartedMs != 0) {
    if (millis() - s_playbackStartedMs > 250) {
      s_status = "Playback done";
      s_playbackStartedMs = 0;
    }
  }

  drawUi();
}
