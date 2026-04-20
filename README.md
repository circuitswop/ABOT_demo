# ABOT

ABOT is an Arduino/ESP32 library for the ABOT robot platform. It wraps the robot hardware into a simple API for motors, display, line sensors, distance sensing, BLE control, audio, GPS, storage, RGB, joystick, switches, and more.

This repository is structured so users can:

- install the library from a GitHub ZIP
- open and upload the demo sketches from `examples/`
- start their own bespoke projects with `#include <ABOT.h>`

## Repository Layout

- `src/` - ABOT library source
- `examples/` - ready-to-upload demo sketches
- `examples/DemoShowcase/` - the main showcase demo
- `examples/StarterProject/` - minimal starting point for custom projects

## Required Arduino Libraries

Install these dependencies in the Arduino IDE before compiling:

- Adafruit GFX Library
- Adafruit SSD1306
- Adafruit VL53L0X
- TinyGPSPlus
- MPU6050
- DabbleESP32

Notes:

- some examples also expect an SD card with audio files
- BLE-based demos require the Dabble mobile app setup that matches your current firmware workflow

## Arduino IDE Install

1. Publish this folder as its own GitHub repository.
2. On GitHub, click `Code` > `Download ZIP`.
3. In Arduino IDE, use `Sketch` > `Include Library` > `Add .ZIP Library...`.
4. Open one of the sketches under `File` > `Examples` > `ABOT`.
5. Select your ESP32 board and COM port, then upload.

## PlatformIO Use

Add the library to your own PlatformIO project and include:

```cpp
#include <ABOT.h>
```

Then initialize the robot in `setup()` and call `ABOT.update()` in `loop()`.

## Quick Start

Use `examples/StarterProject/StarterProject.ino` for a minimal custom project. Use `examples/DemoShowcase/DemoShowcase.ino` if you want the full interactive demo.

## Publish Checklist

- replace the placeholder GitHub URL in `library.properties` and `library.json`
- add a `LICENSE` file before publishing
- create the GitHub repository from this folder
- tag releases if you want users to pin versions
