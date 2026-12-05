/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the MIT License. See LICENSE in the project root.
****************************************************/

#pragma once

#include <FastLED.h>
#include "Rgb565.h"

// How the LED strip is wired inside the matrix panel.
// "Serpentine" (zig-zag) panels reverse direction on every other row/column,
// which is how most cheap 8x8, 16x16 and 32x8 WS2812B panels are built.
enum class LedLayout : uint8_t
{
	RowProgressive,     // every row runs left to right
	RowSerpentine,      // row 0 left to right, row 1 right to left, ...
	ColumnProgressive,  // every column runs top to bottom
	ColumnSerpentine,   // column 0 top to bottom, column 1 bottom to top, ...
};

// Maps (x, y) pixel coordinates to the index of a LED in the strip,
// and copies a TFT sprite into the CRGB buffer used by FastLED.
class LedMatrix
{
public:
	LedMatrix(CRGB* leds, uint8_t width, uint8_t height, LedLayout layout = LedLayout::ColumnSerpentine)
		: _leds(leds), _width(width), _height(height), _layout(layout)
	{
	}

	uint8_t width() const { return _width; }
	uint8_t height() const { return _height; }
	uint16_t count() const { return (uint16_t)_width * _height; }

	// Index of the LED at column x, row y (0, 0 is the top-left corner).
	uint16_t index(uint8_t x, uint8_t y) const
	{
		switch (_layout)
		{
		case LedLayout::RowProgressive:
			return (uint16_t)y * _width + x;
		case LedLayout::RowSerpentine:
			return (uint16_t)y * _width + ((y & 1) ? _width - 1 - x : x);
		case LedLayout::ColumnProgressive:
			return (uint16_t)x * _height + y;
		case LedLayout::ColumnSerpentine:
		default:
			return (uint16_t)x * _height + ((x & 1) ? _height - 1 - y : y);
		}
	}

	void setPixel(uint8_t x, uint8_t y, const CRGB& color)
	{
		if (x < _width && y < _height) _leds[index(x, y)] = color;
	}

	CRGB getPixel(uint8_t x, uint8_t y) const
	{
		return (x < _width && y < _height) ? _leds[index(x, y)] : CRGB(0, 0, 0);
	}

	// Copy a width x height window of the sprite, starting at (srcX, srcY), into the LEDs.
	// Works with any sprite that has readPixel(x, y) returning RGB565 (M5Canvas, TFT_eSprite, LGFX_Sprite...).
	// Call FastLED.show() afterwards to send the data.
	template <typename TSprite>
	void copyFrom(TSprite& sprite, int16_t srcX = 0, int16_t srcY = 0)
	{
		for (uint8_t y = 0; y < _height; y++)
		{
			for (uint8_t x = 0; x < _width; x++)
			{
				uint16_t c = sprite.readPixel(srcX + x, srcY + y);
				_leds[index(x, y)] = CRGB(Rgb565::red(c), Rgb565::green(c), Rgb565::blue(c));
			}
		}
	}

private:
	CRGB* _leds;
	uint8_t _width;
	uint8_t _height;
	LedLayout _layout;
};
