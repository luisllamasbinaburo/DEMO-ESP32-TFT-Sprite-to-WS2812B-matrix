/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the MIT License. See LICENSE in the project root.
****************************************************/

// Minimal example: draw on a 16x16 sprite, show it on the screen and on the LED matrix.

#include <M5Unified.h>
#include <FastLED.h>
#include <SpriteToLedMatrix.h>

// LED matrix configuration
const uint8_t LED_DATA_PIN = 26;        // G26 on the M5StickC Plus header
const uint8_t MATRIX_WIDTH = 16;
const uint8_t MATRIX_HEIGHT = 16;
const uint16_t NUM_LEDS = MATRIX_WIDTH * MATRIX_HEIGHT;
const uint8_t LED_BRIGHTNESS = 10;      // 0-255. Keep it low: 256 LEDs at full white draw ~15 A

CRGB leds[NUM_LEDS];
LedMatrix matrix(leds, MATRIX_WIDTH, MATRIX_HEIGHT, LedLayout::ColumnSerpentine);

M5Canvas ledSprite(&M5.Display);   // what goes to the LEDs, 1 sprite pixel = 1 LED

void setup()
{
	M5.begin();
	M5.Display.setRotation(0);
	M5.Display.fillScreen(TFT_BLACK);

	FastLED.addLeds<WS2812B, LED_DATA_PIN, GRB>(leds, NUM_LEDS).setCorrection(TypicalSMD5050);
	FastLED.setBrightness(LED_BRIGHTNESS);

	ledSprite.setColorDepth(16);
	ledSprite.createSprite(MATRIX_WIDTH, MATRIX_HEIGHT);

	// Any TFT drawing function works on the sprite. Here, a colour gradient.
	for (int y = 0; y < MATRIX_HEIGHT; y++)
	{
		for (int x = 0; x < MATRIX_WIDTH; x++)
		{
			ledSprite.drawPixel(x, y, ledSprite.color565(x * 16, y * 16, 255 - x * 16));
		}
	}

	// Show the sprite on the screen (8x bigger) and as LEDs
	const int left = (M5.Display.width() - MATRIX_WIDTH * 8) / 2;
	ImageScaling::IntegerScale(ledSprite, M5.Display, 8, left, 4);
	drawLedPreview(M5.Display, ledSprite, (M5.Display.width() - MATRIX_WIDTH * 6) / 2, 140, 6);

	// Send the sprite to the matrix
	matrix.copyFrom(ledSprite);
	FastLED.show();
}

void loop()
{
	M5.update();
	delay(100);
}
