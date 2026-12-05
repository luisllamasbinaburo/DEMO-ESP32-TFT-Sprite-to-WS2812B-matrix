/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the MIT License. See LICENSE in the project root.
****************************************************/

// Scale a small image up to the 16x16 matrix and compare two methods:
// nearest neighbour (blocky) and bilinear (smooth). Press button A to switch.

#include <M5Unified.h>
#include <FastLED.h>
#include <SpriteToLedMatrix.h>

const uint8_t LED_DATA_PIN = 26;
const uint8_t MATRIX_WIDTH = 16;
const uint8_t MATRIX_HEIGHT = 16;
const uint16_t NUM_LEDS = MATRIX_WIDTH * MATRIX_HEIGHT;
const uint8_t LED_BRIGHTNESS = 10;

const int SOURCE_SIZE = 3;          // a 3x3 image, scaled up to 16x16

// Source image: 9 colours
const uint16_t SOURCE_COLORS[SOURCE_SIZE * SOURCE_SIZE] = {
	TFT_RED,     TFT_ORANGE, TFT_YELLOW,
	TFT_MAGENTA, TFT_WHITE,  TFT_GREEN,
	TFT_BLUE,    TFT_BLACK,  TFT_CYAN,
};

CRGB leds[NUM_LEDS];
LedMatrix matrix(leds, MATRIX_WIDTH, MATRIX_HEIGHT, LedLayout::ColumnSerpentine);

M5Canvas screen(&M5.Display);
M5Canvas source(&M5.Display);
M5Canvas ledSprite(&M5.Display);

bool useBilinear = true;

void render()
{
	if (useBilinear) ImageScaling::Bilinear(source, ledSprite);
	else ImageScaling::NearestNeighbor(source, ledSprite);

	screen.fillSprite(TFT_BLACK);

	// Top: the source image, 16 px per pixel. A bar under it tells the method: green = bilinear
	const int sourceScale = 16;
	const int left = (screen.width() - SOURCE_SIZE * sourceScale) / 2;
	ImageScaling::IntegerScale(source, screen, sourceScale, left, 32);
	screen.fillRect(left, 32 + SOURCE_SIZE * sourceScale + 16, SOURCE_SIZE * sourceScale, 6, useBilinear ? TFT_GREEN : TFT_ORANGE);

	// Bottom: the 16x16 result as LEDs
	drawLedPreview(screen, ledSprite, (screen.width() - MATRIX_WIDTH * 6) / 2, 140, 6);
	screen.pushSprite(0, 0);

	matrix.copyFrom(ledSprite);
	FastLED.show();
}

void setup()
{
	M5.begin();
	M5.Display.setRotation(0);

	FastLED.addLeds<WS2812B, LED_DATA_PIN, GRB>(leds, NUM_LEDS).setCorrection(TypicalSMD5050);
	FastLED.setBrightness(LED_BRIGHTNESS);

	screen.setColorDepth(16);
	screen.createSprite(M5.Display.width(), M5.Display.height());

	ledSprite.setColorDepth(16);
	ledSprite.createSprite(MATRIX_WIDTH, MATRIX_HEIGHT);

	source.setColorDepth(16);
	source.createSprite(SOURCE_SIZE, SOURCE_SIZE);
	source.pushImage(0, 0, SOURCE_SIZE, SOURCE_SIZE, SOURCE_COLORS);

	render();
}

void loop()
{
	M5.update();

	if (M5.BtnA.wasPressed())
	{
		useBilinear = !useBilinear;
		render();
	}

	delay(20);
}
