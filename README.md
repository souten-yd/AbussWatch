# AbussWatch — ABYSS CLOCK

M5Stack StopWatch (ESP32-S3) dark fantasy endless wave survivor. **Early prototype; firmware build and hardware validation pending.**

## Play
Choose TOUCH (tap a destination or drag) or MOTION (tilt relative to starting pose). All attacks are automatic. Survive 30-second waves, pick one of three blessings, defeat a boss every fifth wave. Bottom PAUSE opens resume, control mode and sound options. High score is saved locally.

## Build
Install PlatformIO Core and connect the watch via USB.

```sh
pio run -e m5stack-stopwatch
pio run -e m5stack-stopwatch -t upload
pio device monitor -b 115200
```

Host simulation tests:
```sh
mkdir -p build
g++ -std=c++17 -Wall -Wextra -Iinclude tests/game_test.cpp -o build/game_test
./build/game_test
```

## Rendering
Static background and RGB565 composition canvases; bounded entity/particle pools; previous/current 32x32 dirty tiles restored and transferred as horizontal runs. Static menus render only on change. Serial output reports render calls, free heap/PSRAM, requested dirty/full pixel counts and rectangle counts (not measured bus bytes). Rich sprite art, sampled voice/music, haptics and gyro fusion are planned, not yet included. See [roadmap](docs/ROADMAP.md).

Development via feature branches and reviewed PRs.
