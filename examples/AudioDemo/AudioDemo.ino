#include <ABOT.h>
#include <vector>

static std::vector<String> tracks;
static unsigned long lastStep = 0;
static int phase = 0;

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  Audio.begin();
  Storage.begin();
  Audio.setVolume(60);
  tracks = Storage.listWavFiles("/");
  Serial.println("Audio example");
  Serial.print("Volume: ");
  Serial.println(Audio.getVolume());
  Serial.print("Tracks: ");
  Serial.println((int)tracks.size());
  for (size_t i = 0; i < tracks.size(); i++) {
    Serial.print(" - ");
    Serial.println(tracks[i]);
  }
}

void loop() {
  ABOT.update();
  Audio.update();
  unsigned long now = millis();
  if (now - lastStep < 1500) return;
  lastStep = now;

  if (phase == 0) {
    if (!tracks.empty()) {
      Audio.play(tracks[0]);
      Serial.println("Play track 0");
    } else {
      Serial.println("No WAV tracks found");
    }
  } else if (phase == 1) {
    Audio.pause(true);
    Serial.println("Pause");
  } else if (phase == 2) {
    Audio.pause(false);
    Serial.println("Resume");
  } else if (phase == 3) {
    Audio.stop();
    Serial.println("Stop");
  } else if (phase == 4) {
    Audio.record("record.wav");
    Serial.println("Record record.wav");
  } else if (phase == 5) {
    Audio.stop();
    Serial.println("Stop record");
  }

  Serial.print("isPlaying: ");
  Serial.println(Audio.isPlaying() ? "YES" : "NO");
  phase = (phase + 1) % 6;
}
