/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the MIT License. See LICENSE in the project root.
****************************************************/

#pragma once

#include <stdint.h>

// Helpers to unpack / pack the RGB565 colours used by TFT sprites.
namespace Rgb565
{
	// Expand 5/6-bit channels to 8 bits, replicating the top bits so that
	// full intensity maps to 255 (not 248 or 252).
	inline uint8_t red(uint16_t c)   { uint8_t v = (c >> 11) & 0x1F; return (v << 3) | (v >> 2); }
	inline uint8_t green(uint16_t c) { uint8_t v = (c >> 5) & 0x3F;  return (v << 2) | (v >> 4); }
	inline uint8_t blue(uint16_t c)  { uint8_t v = c & 0x1F;         return (v << 3) | (v >> 2); }

	inline uint16_t pack(uint8_t r, uint8_t g, uint8_t b)
	{
		return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
	}
}
