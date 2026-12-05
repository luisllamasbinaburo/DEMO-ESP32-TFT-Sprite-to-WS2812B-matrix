/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the MIT License. See LICENSE in the project root.
****************************************************/

// Animate shapes with the usual graphics functions (fillCircle, drawLine, drawRect...)
// and mirror every frame to the LED matrix.

#include <M5Unified.h>
#include <FastLED.h>
#include <SpriteToLedMatrix.h>

const uint8_t LED_DATA_PIN = 26;
const uint8_t MATRIX_WIDTH = 16;
const uint8_t MATRIX_HEIGHT = 16;
const uint16_t NUM_LEDS = MATRIX_WIDTH * MATRIX_HEIGHT;
const uint8_t LED_BRIGHTNESS = 10;

const uint32_t FRAME_MS = 50;

CRGB leds[NUM_LEDS];
LedMatrix matrix(leds, MATRIX_WIDTH, MATRIX_HEIGHT, LedLayout::ColumnSerpentine);

M5Canvas screen(&M5.Display);      // full screen buffer, avoids flicker
M5Canvas ledSprite(&M5.Display);

// Bouncing ball state
float ballX = 4, ballY = 6;
float speedX = 0.45f, speedY = 0.3f;
const int BALL_RADIUS = 3;
uint8_t hue = 0;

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

void drawFrame()
{
	ledSprite.fillSprite(TFT_BLACK);

	// Frame and a rotating line in the centre
	ledSprite.drawRect(0, 0, MATRIX_WIDTH, MATRIX_HEIGHT, TFT_NAVY);
	const float angle = hue * 2 * PI / 256;
	const float cx = (MATRIX_WIDTH - 1) / 2.0f, cy = (MATRIX_HEIGHT - 1) / 2.0f;
	ledSprite.drawLine(cx - 6 * cos(angle), cy - 6 * sin(angle), cx + 6 * cos(angle), cy + 6 * sin(angle), TFT_DARKGREEN);

	// Ball whose colour cycles through the hue wheel
	CRGB rgb = CHSV(hue, 255, 255);
	ledSprite.fillCircle(ballX, ballY, BALL_RADIUS, ledSprite.color565(rgb.r, rgb.g, rgb.b));
}

void updateBall()
{
	ballX += speedX;
	ballY += speedY;
	if (ballX < BALL_RADIUS || ballX > MATRIX_WIDTH - 1 - BALL_RADIUS) speedX = -speedX;
	if (ballY < BALL_RADIUS || ballY > MATRIX_HEIGHT - 1 - BALL_RADIUS) speedY = -speedY;
	hue += 2;
}

void loop()
{
	M5.update();

	updateBall();
	drawFrame();

	screen.fillSprite(TFT_BLACK);
	ImageScaling::IntegerScale(ledSprite, screen, 8, (screen.width() - MATRIX_WIDTH * 8) / 2, 4);
	drawLedPreview(screen, ledSprite, (screen.width() - MATRIX_WIDTH * 6) / 2, 140, 6);
	screen.pushSprite(0, 0);

	matrix.copyFrom(ledSprite);
	FastLED.show();

	delay(FRAME_MS);
}
