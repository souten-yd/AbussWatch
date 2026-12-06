# AbussWatch — ABYSS CLOCK

M5Stack StopWatch (ESP32-S3) dark fantasy endless wave survivor. **v0.0.1-alpha candidate; firmware build and physical hardware acceptance required.**

## Play
Choose TOUCH (tap a destination or drag) or MOTION (hold the desired neutral pose, then tilt; gyro/accelerometer complementary filter). All attacks are automatic. Survive 30-second waves, pick one of three distinct blessings from ten types, defeat a boss every fifth wave. The bottom PAUSE opens resume, control mode and sound options. Best kills are saved locally. Sound includes a synthesized two-channel musical sequence and separate sampled procedural effects; damage triggers a short vibration. No recorded character voice yet.

## Build and flash
Install PlatformIO Core and connect the watch via USB.

```sh
pio run -e m5stack-stopwatch
pio run -e m5stack-stopwatch -t upload
pio device monitor -b 115200
```

[GitHub Actions](https://github.com/souten-yd/AbussWatch/actions) runs host tests and firmware compilation, and uploads a flash bundle after success. See [flash and hardware acceptance instructions](docs/FLASH.md). Existing firmware is overwritten on upload; back up first.

Host simulation tests:
```sh
mkdir -p build
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Iinclude tests/game_test.cpp -o build/game_test
./build/game_test
```

## Rendering
Static background and RGB565 composition canvases; bounded entity/particle pools; previous/current 32x32 dirty tiles restored and transferred as horizontal runs. Static menus render only on change. Enemy silhouettes, animated wings, orbit blades, boss health, ice and venom effects use procedural art. Slash direction lookup avoids per-particle trigonometry. Serial output reports actual rendered frames per second (named render_calls/s), average render time, free heap/PSRAM, requested dirty/full pixel counts and rectangle counts (not measured bus bytes).

Rich sprite art, recorded voice/music, further weapons and long-term progression remain future work. See [roadmap](docs/ROADMAP.md).

Development via feature branches and reviewed PRs.
