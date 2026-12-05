/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the MIT License. See LICENSE in the project root.
****************************************************/

// Your PC screen (or a webcam, or a video) on the LED matrix, over WiFi.
//
// The PC runs the sender of https://github.com/luisllamasbinaburo/ESP32-VideoStreaming
// and sends 128x128 JPEG frames. Each frame is decoded into a sprite, averaged down
// to 16x16 and copied to the LEDs. The screen shows the frame and the LEDs side by side.
//
//   dotnet run --project sender/VideoStreaming.Sender -c Release -- --host <IP on the screen>
//
// Button A: LED brightness.

#include <M5Unified.h>
#include <WiFi.h>
#include <FastLED.h>
#include <SpriteToLedMatrix.h>
#include "FrameReceiver.h"

// Your WiFi network
const char* WIFI_SSID = "your-ssid";
const char* WIFI_PASSWORD = "your-password";

const uint8_t LED_DATA_PIN = 26;
const uint8_t MATRIX_WIDTH = 16;
const uint8_t MATRIX_HEIGHT = 16;
const uint16_t NUM_LEDS = MATRIX_WIDTH * MATRIX_HEIGHT;
const uint8_t BRIGHTNESS_LEVELS[] = { 8, 16, 32, 64 };  // button A cycles through them

const uint16_t TCP_PORT = 63333;
const int FRAME_SIZE = 128;        // frames asked to the PC: 128 = 16 x 8
const int FRAME_BOX = 115;         // size of the frame on the screen
const int PREVIEW_PITCH = 7;       // pixels per LED in the preview
const float LED_GAMMA = 2.2f;
const unsigned long IDLE_AFTER_MS = 3000;

CRGB leds[NUM_LEDS];
LedMatrix matrix(leds, MATRIX_WIDTH, MATRIX_HEIGHT, LedLayout::ColumnSerpentine);

M5Canvas screen(&M5.Display);
M5Canvas frameSprite(&M5.Display);  // the received frame, scaled to FRAME_BOX
M5Canvas ledSprite(&M5.Display);    // 16x16 average of the frame

FrameReceiver receiver;
uint8_t gammaTable[256];
int brightnessLevel = 1;
unsigned long lastFrameAt = 0;

// LEDs are linear, our eyes are not: without this, dark colours look washed out
void applyGamma()
{
	for (int i = 0; i < NUM_LEDS; i++)
	{
		leds[i].r = gammaTable[leds[i].r];
		leds[i].g = gammaTable[leds[i].g];
		leds[i].b = gammaTable[leds[i].b];
	}
}

void drawMessage(const char* title, const String& line1, const String& line2)
{
	const int cx = screen.width() / 2, cy = screen.height() / 2;
	screen.fillScreen(TFT_BLACK);
	screen.setTextDatum(textdatum_t::middle_center);
	screen.setFont(&fonts::Font2);
	screen.setTextColor(TFT_ORANGE);
	screen.drawString(title, cx, cy - 22);
	screen.setTextColor(TFT_WHITE);
	screen.drawString(line1, cx, cy);
	screen.setTextColor(TFT_DARKGREY);
	screen.drawString(line2, cx, cy + 22);
	screen.pushSprite(0, 0);
}

void connectWifi()
{
	WiFi.mode(WIFI_STA);
	WiFi.setSleep(false);  // power saving adds a lot of latency to every frame
	WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
	drawMessage("Connecting to WiFi", WIFI_SSID, "");
	while (WiFi.status() != WL_CONNECTED) delay(100);
}

void drawFrame()
{
	// Ask for the next frame now, so the PC grabs and encodes it while we draw this one
	receiver.requestNext(millis());

	// Decode, scaled to fit the box
	frameSprite.fillSprite(TFT_BLACK);
	if (!frameSprite.drawJpg(receiver.data(), receiver.size(), 0, 0, FRAME_BOX, FRAME_BOX, 0, 0, 0.0f, 0.0f, datum_t::middle_center)) return;

	// Each LED is the average of the block of pixels it covers (about 7x7 here)
	ImageScaling::Average(frameSprite, ledSprite);
	matrix.copyFrom(ledSprite);
	applyGamma();
	FastLED.show();

	// Left: the frame. Right: the LEDs
	const int frameY = (screen.height() - FRAME_BOX) / 2;
	const int previewSize = PREVIEW_PITCH * MATRIX_WIDTH;
	screen.fillScreen(TFT_BLACK);
	frameSprite.pushSprite(&screen, 3, frameY);
	drawLedPreview(screen, ledSprite, FRAME_BOX + 6 + (screen.width() - FRAME_BOX - 9 - previewSize) / 2, (screen.height() - previewSize) / 2, PREVIEW_PITCH);
	screen.pushSprite(0, 0);

	lastFrameAt = millis();
}

void setup()
{
	M5.begin();
	M5.Display.setRotation(1);  // landscape: frame and LEDs side by side

	FastLED.addLeds<WS2812B, LED_DATA_PIN, GRB>(leds, NUM_LEDS);
	FastLED.setBrightness(BRIGHTNESS_LEVELS[brightnessLevel]);
	for (int i = 0; i < 256; i++) gammaTable[i] = (uint8_t)(powf(i / 255.0f, LED_GAMMA) * 255.0f + 0.5f);

	screen.setColorDepth(16);
	screen.createSprite(M5.Display.width(), M5.Display.height());
	frameSprite.setColorDepth(16);
	frameSprite.createSprite(FRAME_BOX, FRAME_BOX);
	ledSprite.setColorDepth(16);
	ledSprite.createSprite(MATRIX_WIDTH, MATRIX_HEIGHT);

	FastLED.clear(true);
	connectWifi();
	receiver.begin(TCP_PORT, FRAME_SIZE, FRAME_SIZE);
}

void loop()
{
	M5.update();
	if (M5.BtnA.wasPressed())
	{
		brightnessLevel = (brightnessLevel + 1) % (int)(sizeof(BRIGHTNESS_LEVELS) / sizeof(BRIGHTNESS_LEVELS[0]));
		FastLED.setBrightness(BRIGHTNESS_LEVELS[brightnessLevel]);
		FastLED.show();
	}

	const unsigned long now = millis();
	if (receiver.poll(now))
	{
		drawFrame();
	}
	else if (lastFrameAt == 0 || now - lastFrameAt > IDLE_AFTER_MS)
	{
		// Waiting screen with the IP to give to the sender, LEDs off
		static unsigned long lastMessageAt = 0;
		if (lastFrameAt != 0 || lastMessageAt == 0 || now - lastMessageAt >= 500)
		{
			if (lastFrameAt != 0) FastLED.clear(true);
			lastMessageAt = now;
			lastFrameAt = 0;
			drawMessage(receiver.hasClient() ? "Connected, waiting" : "Run the sender on your PC", WiFi.localIP().toString(), "port " + String(TCP_PORT));
		}
	}
}
