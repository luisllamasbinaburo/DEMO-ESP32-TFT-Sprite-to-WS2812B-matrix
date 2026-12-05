/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the MIT License. See LICENSE in the project root.
****************************************************/

// Classic "Doom fire" effect simulated at 64x64 and shrunk to the 16x16 LED matrix.
//
// Every cell stores a heat value. On each frame a cell copies the heat of the cell just
// below it (with a random sideways offset) and loses a random amount, so heat rises,
// flickers and cools. The randomness in the cooling is what makes the flame tongues.
// Hot cells are fed by a "heat source" shape. A palette turns heat into colour.
//
// Button A: turn the fire on / off (it burns out slowly).
// Button B: change the shape of the heat source.

#include <M5Unified.h>
#include <FastLED.h>
#include <SpriteToLedMatrix.h>

const uint8_t LED_DATA_PIN = 26;
const uint8_t MATRIX_WIDTH = 16;
const uint8_t MATRIX_HEIGHT = 16;
const uint16_t NUM_LEDS = MATRIX_WIDTH * MATRIX_HEIGHT;
const uint8_t LED_BRIGHTNESS = 40;

const int FIRE_SIZE = 64;           // simulation resolution (4x the matrix)
const uint8_t SOURCE_HEAT = 36;     // heat of the source cells (index in FIRE_PALETTE)
const float WIND = 0.1f;            // sideways drift, from -1 to 1
const int MAX_COOLING = 2;          // a cell loses 0..MAX_COOLING units of heat per row. Lower = taller flames

// Heat (0..36) to RGB565: black -> red -> orange -> yellow -> white
const uint16_t FIRE_PALETTE[] = {
	0x0020, 0x1820, 0x2860, 0x4060, 0x50A0, 0x60E0, 0x70E0, 0x8920, 0x9960,
	0xA9E0, 0xBA20, 0xC220, 0xDA60, 0xDAA0, 0xDAA0, 0xD2E0, 0xD2E0, 0xD321,
	0xCB61, 0xCBA1, 0xCBE1, 0xCC22, 0xC422, 0xC462, 0xC4A3, 0xBCE3, 0xBCE3,
	0xBD24, 0xBD24, 0xBD65, 0xB565, 0xB5A5, 0xB5A6, 0xCE6D, 0xDEF3, 0xEF78,
	0xFFFF,
};

enum class SourceShape : uint8_t { Floor, Block, Ring, Count };

CRGB leds[NUM_LEDS];
LedMatrix matrix(leds, MATRIX_WIDTH, MATRIX_HEIGHT, LedLayout::ColumnSerpentine);

M5Canvas screen(&M5.Display);
M5Canvas fireSprite(&M5.Display);  // 64x64 fire
M5Canvas ledSprite(&M5.Display);   // 16x16 downscaled fire

uint8_t heat[FIRE_SIZE][FIRE_SIZE];       // [y][x]
bool isSource[FIRE_SIZE][FIRE_SIZE];      // cells that are always hot while the fire is on
bool fireOn = true;
SourceShape shape = SourceShape::Floor;

void buildSource()
{
	for (int y = 0; y < FIRE_SIZE; y++)
	{
		for (int x = 0; x < FIRE_SIZE; x++)
		{
			bool on = false;
			switch (shape)
			{
			case SourceShape::Floor:   // a line along the bottom
				on = y >= FIRE_SIZE - 2;
				break;
			case SourceShape::Block:   // a block in the lower half
				on = x >= 16 && x < 48 && y >= 44 && y < 56;
				break;
			case SourceShape::Ring:    // the outline of a circle
			{
				const int dx = x - FIRE_SIZE / 2, dy = y - 40;
				const int d2 = dx * dx + dy * dy;
				on = d2 >= 12 * 12 && d2 <= 14 * 14;
				break;
			}
			default:
				break;
			}
			isSource[y][x] = on;
		}
	}
}

// Integer offset that is "value" on average: e.g. 0.8 -> 1 with 80% chance, 0 otherwise
int randomStep(float value)
{
	const int base = (int)floor(value);
	return base + (random(1000) < (value - base) * 1000 ? 1 : 0);
}

void updateFire()
{
	// Top to bottom, so each cell reads the row below before that row is updated
	for (int y = 0; y < FIRE_SIZE; y++)
	{
		for (int x = 0; x < FIRE_SIZE; x++)
		{
			int srcX = x - (random(3) - 1) - randomStep(WIND);
			int srcY = y + 1;
			srcX = constrain(srcX, 0, FIRE_SIZE - 1);
			srcY = constrain(srcY, 0, FIRE_SIZE - 1);

			const int value = (fireOn && isSource[srcY][srcX]) ? SOURCE_HEAT : heat[srcY][srcX];
			const int cooled = value - random(MAX_COOLING + 1);
			heat[y][x] = cooled > 0 ? cooled : 0;
		}
	}
}

void drawFire()
{
	for (int y = 0; y < FIRE_SIZE; y++)
	{
		for (int x = 0; x < FIRE_SIZE; x++)
		{
			fireSprite.drawPixel(x, y, FIRE_PALETTE[heat[y][x]]);
		}
	}
}

void setup()
{
	M5.begin();
	M5.Display.setRotation(0);

	FastLED.addLeds<WS2812B, LED_DATA_PIN, GRB>(leds, NUM_LEDS).setCorrection(TypicalSMD5050);
	FastLED.setBrightness(LED_BRIGHTNESS);

	screen.setColorDepth(16);
	screen.createSprite(M5.Display.width(), M5.Display.height());

	fireSprite.setColorDepth(16);
	fireSprite.createSprite(FIRE_SIZE, FIRE_SIZE);

	ledSprite.setColorDepth(16);
	ledSprite.createSprite(MATRIX_WIDTH, MATRIX_HEIGHT);

	memset(heat, 0, sizeof(heat));
	buildSource();
}

void loop()
{
	M5.update();
	if (M5.BtnA.wasPressed()) fireOn = !fireOn;
	if (M5.BtnB.wasPressed())
	{
		shape = (SourceShape)(((uint8_t)shape + 1) % (uint8_t)SourceShape::Count);
		buildSource();
	}

	updateFire();
	drawFire();
	ImageScaling::Average(fireSprite, ledSprite);

	// Top: the 64x64 fire at 2x. Bottom: the 16x16 result as LEDs
	screen.fillSprite(TFT_BLACK);
	ImageScaling::IntegerScale(fireSprite, screen, 2, (screen.width() - FIRE_SIZE * 2) / 2, 4);
	drawLedPreview(screen, ledSprite, (screen.width() - MATRIX_WIDTH * 6) / 2, 140, 6);
	screen.pushSprite(0, 0);

	matrix.copyFrom(ledSprite);
	FastLED.show();
}
