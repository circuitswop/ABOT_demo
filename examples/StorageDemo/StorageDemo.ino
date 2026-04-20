#include <ABOT.h>
#include <vector>

void setup() {
  Serial.begin(115200);
  ABOT.begin();
  Storage.begin();
  Serial.println("Storage example");
}

void loop() {
  ABOT.update();

  bool available = Storage.available();
  std::vector<String> files = Storage.listWavFiles("/");

  Serial.print("Available: ");
  Serial.print(available ? "YES" : "NO");
  Serial.print("  WAV count: ");
  Serial.println((int)files.size());

  for (size_t i = 0; i < files.size(); i++) {
    Serial.print("WAV[");
    Serial.print((int)i);
    Serial.print("]: ");
    Serial.println(files[i]);
  }

  delay(3000);
}
