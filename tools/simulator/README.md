# Simulator

Runs the real examples on the PC and records them as animated GIFs: the M5StickC Plus screen on the left, the 16×16 LED matrix on the right. It generates the images of the main README.

## Build and run

You need CMake and a C++17 compiler (Visual Studio, GCC or Clang).

```bash
cmake -S tools/simulator -B tools/simulator/build
cmake --build tools/simulator/build --config Release
```

There is one executable per example. From the repository root:

```bash
for n in 01_Basic 02_Shapes 03_Sprite 04_Scaling 05_WireframeCube 06_Fire; do
  tools/simulator/build/Release/${n}_sim docs/images/$n.gif        # Visual Studio
  # tools/simulator/build/${n}_sim docs/images/$n.gif              # GCC / Clang
  magick docs/images/$n.gif -layers OptimizeFrame -layers OptimizeTransparency docs/images/$n.gif    # optional, makes it much smaller
done
```

## How it works

- `main.cpp` `#include`s the example `.ino` (`SKETCH_FILE`, set by CMake), so the simulated code is exactly the one you upload.
- `fake/` holds minimal versions of `Arduino.h`, `M5Unified.h` and `FastLED.h`: an RGB565 canvas in RAM, a virtual clock (`delay()` advances it) and buttons pressed by a script.
- `scriptFor()` in `main.cpp` sets, for each example, how long to record and when to press A or B.
- After each `loop()` the simulator draws the screen and reads every LED back through the sketch's `matrix` (so the serpentine mapping is exercised too), then writes the frames with `GifWriter.h` and a 256-colour palette.
- `random()` is deterministic, so the GIFs are reproducible.
