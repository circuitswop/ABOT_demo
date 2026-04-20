#include <ABOT.h>
#include <vector>

static std::vector<String> tracks;
static int indexTrack = 0;
static bool playing = true;

void setup() {
  ABOT.begin();
  tracks = Storage.listWavFiles("/Music");
  if (tracks.size() > 0) {
    Audio.play(String("/Music/") + tracks[indexTrack]);
  }
}

void loop() {
  ABOT.update();
  if (BLE.isButtonPressed(BLECircle) && tracks.size() > 0) {
    indexTrack++;
    if (indexTrack >= (int)tracks.size()) indexTrack = 0;
    Audio.play(String("/Music/") + tracks[indexTrack]);
  }
  if (BLE.isButtonPressed(BLESquare) && tracks.size() > 0) {
    indexTrack--;
    if (indexTrack < 0) indexTrack = (int)tracks.size() - 1;
    Audio.play(String("/Music/") + tracks[indexTrack]);
  }
  if (BLE.isButtonPressed(BLEStart)) {
    playing = !playing;
    Audio.pause(!playing);
  }

  Display.clear();
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  Display.setCursor(0, 0);
  Display.print("Player");
  Display.setCursor(0, 10);
  if (tracks.size() > 0) Display.print(tracks[indexTrack]);
  else Display.print("No tracks");
  Display.setCursor(0, 20);
  Display.print(playing ? "Playing" : "Paused");
  Display.display();
}
