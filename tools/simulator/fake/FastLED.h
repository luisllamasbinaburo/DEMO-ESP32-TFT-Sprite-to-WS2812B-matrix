// Minimal FastLED API for the PC simulator: CRGB, CHSV and a FastLED object that remembers
// the LED buffer so the simulator can draw the matrix.
#pragma once

#include "Arduino.h"

struct CHSV
{
	uint8_t h, s, v;
	CHSV(uint8_t hue, uint8_t sat, uint8_t val) : h(hue), s(sat), v(val) {}
};

struct CRGB
{
	uint8_t r = 0, g = 0, b = 0;
	CRGB() {}
	CRGB(uint8_t red, uint8_t green, uint8_t blue) : r(red), g(green), b(blue) {}

	// Plain HSV to RGB (FastLED uses a "rainbow" variant; close enough for previews)
	CRGB(const CHSV& hsv)
	{
		const float h = hsv.h * 6.0f / 256.0f, s = hsv.s / 255.0f, v = hsv.v / 255.0f;
		const int i = (int)h;
		const float f = h - i;
		const float p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
		float rr, gg, bb;
		switch (i % 6)
		{
		case 0: rr = v; gg = t; bb = p; break;
		case 1: rr = q; gg = v; bb = p; break;
		case 2: rr = p; gg = v; bb = t; break;
		case 3: rr = p; gg = q; bb = v; break;
		case 4: rr = t; gg = p; bb = v; break;
		default: rr = v; gg = p; bb = q; break;
		}
		r = (uint8_t)(rr * 255); g = (uint8_t)(gg * 255); b = (uint8_t)(bb * 255);
	}
};

// Chipsets, colour orders and corrections are only tags in the simulator
struct WS2812B {};
struct WS2812 {};
enum EOrder { RGB, GRB, BRG };
const uint32_t TypicalSMD5050 = 0xFFB0F0;
const uint32_t TypicalLEDStrip = 0xFFB0F0;

struct SimLedController
{
	SimLedController& setCorrection(uint32_t) { return *this; }
};

class SimFastLED
{
public:
	template <typename CHIPSET, uint8_t DATA_PIN, EOrder ORDER>
	SimLedController& addLeds(CRGB* leds, int count)
	{
		_leds = leds;
		_count = count;
		return _controller;
	}

	void setBrightness(uint8_t b) { _brightness = b; }
	void show() { _shows++; }

	CRGB* leds() const { return _leds; }
	int count() const { return _count; }

private:
	CRGB* _leds = nullptr;
	int _count = 0;
	uint8_t _brightness = 255;
	uint32_t _shows = 0;
	SimLedController _controller;
};

inline SimFastLED FastLED;
