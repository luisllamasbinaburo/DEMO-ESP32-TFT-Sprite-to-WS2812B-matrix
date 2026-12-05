/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the MIT License. See LICENSE in the project root.
****************************************************/

// Show a 16x16 image stored as an RGB565 array (pushImage) on the screen and the LED matrix.
// Two frames alternate to make a beating heart.

#include <M5Unified.h>
#include <FastLED.h>
#include <SpriteToLedMatrix.h>

#include "sprite.h"

const uint8_t LED_DATA_PIN = 26;
const uint8_t MATRIX_WIDTH = 16;
const uint8_t MATRIX_HEIGHT = 16;
const uint16_t NUM_LEDS = MATRIX_WIDTH * MATRIX_HEIGHT;
const uint8_t LED_BRIGHTNESS = 10;

const uint32_t BEAT_MS[] = { 450, 150, 150, 150 };   // big, small, big, small: "lub-dub"

CRGB leds[NUM_LEDS];
LedMatrix matrix(leds, MATRIX_WIDTH, MATRIX_HEIGHT, LedLayout::ColumnSerpentine);

M5Canvas screen(&M5.Display);
M5Canvas ledSprite(&M5.Display);

uint8_t step = 0;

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
}

void loop()
{
	M5.update();

	ledSprite.pushImage(0, 0, SPRITE_SIZE, SPRITE_SIZE, step % 2 == 0 ? HEART_BIG : HEART_SMALL);

	screen.fillSprite(TFT_BLACK);
	ImageScaling::IntegerScale(ledSprite, screen, 8, (screen.width() - MATRIX_WIDTH * 8) / 2, 4);
	drawLedPreview(screen, ledSprite, (screen.width() - MATRIX_WIDTH * 6) / 2, 140, 6);
	screen.pushSprite(0, 0);

	matrix.copyFrom(ledSprite);
	FastLED.show();

	delay(BEAT_MS[step]);
	step = (step + 1) % 4;
}
