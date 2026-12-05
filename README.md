# TFT Sprite to WS2812B matrix

Draw on a TFT sprite with the usual graphics functions and show it on a 16×16 WS2812B LED matrix, using an M5StickC Plus.

<p align="center">
  <img src="docs/images/06_Fire.gif" alt="Fire effect on the M5StickC Plus screen and on a 16x16 LED matrix" width="500">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-ESP32-blue" alt="ESP32">
  <img src="https://img.shields.io/badge/device-M5StickC%20Plus-orange" alt="M5StickC Plus">
  <img src="https://img.shields.io/badge/framework-Arduino-00979D" alt="Arduino">
  <a href="https://github.com/luisllamasbinaburo/DEMO-ESP32-TFT-Sprite-to-WS2812B-matrix/actions/workflows/ci.yml"><img src="https://github.com/luisllamasbinaburo/DEMO-ESP32-TFT-Sprite-to-WS2812B-matrix/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <img src="https://img.shields.io/badge/license-MIT-green" alt="MIT license">
</p>

An LED matrix is just a very small, very bright screen. So instead of computing LED indices by hand, draw on a sprite (an image in RAM) with `fillCircle`, `drawLine`, `pushImage`... and copy it to the LEDs. Anything you can draw on a TFT, you can show on the matrix.

The trick for good-looking effects is to **render at a higher resolution and shrink**. The fire and the 3D wireframe are computed at 64×64 and reduced to 16×16 with an area average, which works as anti-aliasing: a thin line that covers a quarter of a LED lights it at a quarter of the brightness.

The idea is explained on the blog: [WS2812B LED matrix with Arduino](https://www.luisllamas.es/en/ws2812b-led-matrix-arduino/).

## Features

- **Sprite → LEDs in one call**: `matrix.copyFrom(sprite)`. Works with `M5Canvas`, `TFT_eSprite` and `LGFX_Sprite`.
- **Any wiring**: row or column, progressive or serpentine (zig-zag) panels.
- **Image scaling**: area average (downscale), bilinear and nearest neighbour (upscale), integer zoom.
- **On-screen preview** of the LEDs, so you see on the TFT what the matrix shows.
- **7 examples**, from a gradient to a 3D teapot, a fire effect and your PC screen streamed over WiFi.
- **PC simulator** that runs the real examples 01 to 06 and records their GIFs.

## Contents

- [How it works](#how-it-works)
- [Hardware](#hardware)
- [Getting started](#getting-started)
- [Examples](#examples)
- [API](#api)
- [Configuration](#configuration)
- [Simulator](#simulator)
- [Project structure](#project-structure)
- [License](#license)

## How it works

```
 draw (64x64 sprite) ──► ImageScaling::Average ──► 16x16 sprite ──► LedMatrix::copyFrom ──► FastLED.show()
                                                        │
                                                        └──► drawLedPreview (screen)
```

1. **Draw** on an `M5Canvas` with any M5GFX function. It is RGB565, 2 bytes per pixel.
2. **Shrink** it to the size of the matrix if you drew it bigger. `Average` gives each LED the area-weighted mean of the pixels it covers. `NearestNeighbor` would pick a single pixel and lose thin lines.
3. **Copy** each pixel to the `CRGB` buffer of FastLED. The 5/6-bit RGB565 channels are expanded to 8 bits, and `LedMatrix::index(x, y)` turns the coordinates into the position of the LED in the strip.
4. **Show** with `FastLED.show()`.

Most panels are a single strip folded in a zig-zag, so every other row (or column) runs backwards. With `LedLayout::ColumnSerpentine` the LED index is:

```cpp
index = x * height + (x is odd ? height - 1 - y : y);
```

If your image appears mirrored, rotated or scrambled, change the `LedLayout` (see [Configuration](#configuration)).

## Hardware

| Device | Status |
|---|---|
| M5StickC Plus | ✅ tested on hardware |
| M5StickC Plus2 | 🟡 compiles, not tested |

Plus a WS2812B LED matrix (16×16 by default) and a 5 V power supply.

<p align="center">
  <img src="docs/images/wiring.svg" alt="Wiring: G26 to DIN, common GND, 5 V supply to the matrix" width="640">
</p>

| M5StickC Plus | LED matrix | 5 V supply |
|---|---|---|
| G26 | DIN | |
| GND | GND | GND |
| | 5V | +5 V |

> [!WARNING]
> 256 LEDs at full white draw about 15 A. The examples use a low brightness (10-40 out of 255), but power the matrix from its own 5 V supply and connect the grounds together.

## Getting started

### Arduino IDE

1. Add the ESP32 boards. In *File → Preferences → Additional boards manager URLs* add:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
   Then install **esp32** by Espressif in *Tools → Board → Boards Manager* (tested with 4.0.0).
2. Install these libraries from *Tools → Manage Libraries*:
   - **FastLED** 3.10.10 or later (3.5.0 does not compile with ESP32 core 4.x)
   - **M5Unified** 0.3.1 or later, with **M5GFX** 0.3.1 or later
3. Install this repository as a library: download the [ZIP](https://github.com/luisllamasbinaburo/DEMO-ESP32-TFT-Sprite-to-WS2812B-matrix/archive/refs/heads/main.zip) and add it with *Sketch → Include Library → Add .ZIP Library*.
4. Open an example in *File → Examples → SpriteToLedMatrix*. `06_Fire` is the most showy one.
5. Select *Tools → Board → esp32 → M5StickCPlus* and the port, then upload.

### arduino-cli

From the repository folder:

```bash
arduino-cli lib install FastLED M5Unified M5GFX
arduino-cli compile -b esp32:esp32:m5stack_stickc_plus --library . examples/06_Fire
```

### Minimal sketch

```cpp
#include <M5Unified.h>
#include <FastLED.h>
#include <SpriteToLedMatrix.h>

const uint8_t LED_DATA_PIN = 26;
const uint8_t MATRIX_WIDTH = 16;
const uint8_t MATRIX_HEIGHT = 16;
const uint16_t NUM_LEDS = MATRIX_WIDTH * MATRIX_HEIGHT;

CRGB leds[NUM_LEDS];
LedMatrix matrix(leds, MATRIX_WIDTH, MATRIX_HEIGHT, LedLayout::ColumnSerpentine);
M5Canvas ledSprite(&M5.Display);

void setup()
{
	M5.begin();
	FastLED.addLeds<WS2812B, LED_DATA_PIN, GRB>(leds, NUM_LEDS);
	FastLED.setBrightness(10);

	ledSprite.setColorDepth(16);
	ledSprite.createSprite(MATRIX_WIDTH, MATRIX_HEIGHT);
	ledSprite.fillSprite(TFT_BLACK);
	ledSprite.fillCircle(7, 7, 5, TFT_RED);

	matrix.copyFrom(ledSprite);
	FastLED.show();
}

void loop()
{
}
```

## Examples

| | Example | What it shows | Buttons |
|---|---|---|---|
| <img src="docs/images/01_Basic.gif" width="200"> | [01_Basic](examples/01_Basic/01_Basic.ino) | Minimal sketch: draw a gradient pixel by pixel and send it once. | – |
| <img src="docs/images/02_Shapes.gif" width="200"> | [02_Shapes](examples/02_Shapes/02_Shapes.ino) | Animation with `fillCircle`, `drawLine` and `drawRect`, redrawn every frame. | – |
| <img src="docs/images/03_Sprite.gif" width="200"> | [03_Sprite](examples/03_Sprite/03_Sprite.ino) | A 16×16 image stored as an RGB565 array and drawn with `pushImage`. | – |
| <img src="docs/images/04_Scaling.gif" width="200"> | [04_Scaling](examples/04_Scaling/04_Scaling.ino) | A 3×3 image scaled up to 16×16: bilinear (green bar) vs. nearest neighbour (orange bar). | A: switch method |
| <img src="docs/images/05_WireframeCube.gif" width="200"> | [05_WireframeCube](examples/05_WireframeCube/05_WireframeCube.ino) | 3D wireframe rendered at 64×64 and averaged down to 16×16. | A: cube / Utah teapot |
| <img src="docs/images/06_Fire.gif" width="200"> | [06_Fire](examples/06_Fire/06_Fire.ino) | "Doom fire" simulated at 64×64 and averaged down to 16×16. | A: fire on / off<br>B: heat source shape |
| <img src="docs/images/07_Streaming.gif" width="200"> | [07_Streaming](examples/07_Streaming/07_Streaming.ino) | Your PC screen, a webcam or a video on the matrix, over WiFi. Needs the sender of [ESP32-VideoStreaming](https://github.com/luisllamasbinaburo/ESP32-VideoStreaming) on the PC (image: illustration). | A: LED brightness |

On the M5StickC Plus, button A is the big button under the screen and B is the one on the right side.

### The fire

Every cell holds a heat value from 0 to 36. On each frame, every cell copies the heat of the cell below it, shifted at random one cell left or right, and loses a random amount between 0 and 2. So heat rises, flickers and cools. The cells of the "heat source" (a line, a block or a ring) stay at maximum heat while the fire is on. A 37-colour palette turns heat into colour: black, red, orange, yellow and white.

### Streaming

`07_Streaming` turns the matrix into a tiny second monitor. On the PC, the sender of [ESP32-VideoStreaming](https://github.com/luisllamasbinaburo/ESP32-VideoStreaming) grabs the screen around the mouse pointer (or a webcam, or a video), and sends it as 128×128 JPEG frames. The ESP32 decodes each one into a sprite, averages it down to 16×16 with `ImageScaling::Average` and copies it to the LEDs, with gamma correction so dark colours do not look washed out.

1. Write your WiFi name and password at the top of `07_Streaming.ino` and upload it. The screen shows the IP address.
2. On the PC, from a clone of ESP32-VideoStreaming: `dotnet run --project sender/VideoStreaming.Sender -c Release -- --host <IP>`

## API

Include `<SpriteToLedMatrix.h>`. The sprite functions are templates, so they work with any sprite or display that has the methods they use (`readPixel`, `drawPixel`, `fillRect`, `fillCircle`).

### `LedMatrix`

| Member | Description |
|---|---|
| `LedMatrix(CRGB* leds, uint8_t width, uint8_t height, LedLayout layout = LedLayout::ColumnSerpentine)` | Wraps the FastLED buffer. |
| `void copyFrom(TSprite& sprite, int16_t srcX = 0, int16_t srcY = 0)` | Copies a `width × height` window of the sprite (RGB565) to the LEDs. Call `FastLED.show()` afterwards. |
| `uint16_t index(uint8_t x, uint8_t y) const` | Position in the strip of the LED at (x, y). (0, 0) is the top-left corner. |
| `void setPixel(uint8_t x, uint8_t y, const CRGB& color)` | Sets one LED by coordinates. |
| `CRGB getPixel(uint8_t x, uint8_t y) const` | Reads one LED by coordinates. |
| `width()`, `height()`, `count()` | Size of the matrix. |

`LedLayout`: `RowProgressive`, `RowSerpentine`, `ColumnProgressive`, `ColumnSerpentine`.

### `ImageScaling`

All functions read `src` and write `dst`, using the size of each sprite.

| Function | Use |
|---|---|
| `ImageScaling::Average(src, dst)` | Downscale. Area-weighted mean: smooth, keeps thin lines. |
| `ImageScaling::NearestNeighbor(src, dst)` | Up or down. Fast and blocky. |
| `ImageScaling::Bilinear(src, dst)` | Upscale. Blends the 4 nearest pixels. |
| `ImageScaling::IntegerScale(src, dst, factor, dstX = 0, dstY = 0)` | Draws `src` into `dst` at (dstX, dstY), each pixel as a `factor × factor` block. |

### Other helpers

| Function | Description |
|---|---|
| `drawLedPreview(gfx, sprite, x, y, pitch, background = 0x0000)` | Draws the sprite as a grid of round LEDs, `pitch` pixels apart. |
| `Rgb565::red(c)`, `green(c)`, `blue(c)`, `pack(r, g, b)` | Convert between RGB565 and 8-bit channels. |

## Configuration

Every example has its settings at the top of the `.ino`:

| Constant | Default | Description |
|---|---|---|
| `LED_DATA_PIN` | `26` | GPIO connected to DIN of the matrix. |
| `MATRIX_WIDTH`, `MATRIX_HEIGHT` | `16`, `16` | Size of the matrix in LEDs. |
| `LED_BRIGHTNESS` | `10` to `40` | Global brightness (0-255). Mind the power supply. |
| `LedLayout::...` | `ColumnSerpentine` | How the strip runs inside your panel. |

If red and green are swapped, change the colour order `GRB` in `FastLED.addLeds<WS2812B, LED_DATA_PIN, GRB>`.

`06_Fire` also has `FIRE_SIZE`, `SOURCE_HEAT`, `WIND` and `MAX_COOLING` (lower = taller flames). `05_WireframeCube` has `CAMERA_DISTANCE`, `FOCAL_LENGTH`, `PITCH_DEG` and `YAW_STEP_DEG`.

## Simulator

`tools/simulator` compiles each example for the PC against small fake versions of `M5Unified.h` and `FastLED.h`, runs it with scripted button presses and records a GIF. That is how the images of examples 01 to 06 are made (`07_Streaming` needs WiFi and a PC, so its image is an illustration). You need CMake and a C++17 compiler (Visual Studio, GCC or Clang).

```bash
cmake -S tools/simulator -B tools/simulator/build
cmake --build tools/simulator/build --config Release

# One executable per example. Visual Studio puts them in build/Release, GCC / Clang in build/
tools/simulator/build/Release/06_Fire_sim docs/images/06_Fire.gif
```

The GIFs are written with full frames. To make them smaller, optimise them with ImageMagick:

```bash
magick docs/images/06_Fire.gif -layers OptimizeFrame -layers OptimizeTransparency docs/images/06_Fire.gif
```

## Project structure

```
├── src/                     the library (header only)
│   ├── SpriteToLedMatrix.h  include this one
│   ├── LedMatrix.h          sprite → CRGB buffer, matrix layouts
│   ├── ImageScaling.h       Average, Bilinear, NearestNeighbor, IntegerScale
│   ├── LedPreview.h         draw the LEDs on the screen
│   └── Rgb565.h             colour conversion
├── examples/                01_Basic … 07_Streaming
├── tools/simulator/         PC simulator that generates the GIFs
└── docs/images/             GIFs and wiring diagram
```

## License

MIT. See [LICENSE](LICENSE).

Made by [Luis Llamas](https://www.luisllamas.es).
