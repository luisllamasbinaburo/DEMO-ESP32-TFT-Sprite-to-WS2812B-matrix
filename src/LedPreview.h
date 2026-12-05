/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the MIT License. See LICENSE in the project root.
****************************************************/

#pragma once

#include <stdint.h>

// Draw a small sprite as a grid of round "LEDs", so the screen shows what the matrix shows.
// pitch: distance in pixels between LED centres. Works with any display or sprite that
// has fillRect / fillCircle (M5.Display, M5Canvas, TFT_eSprite...).
template <typename TGfx, typename TSprite>
void drawLedPreview(TGfx& gfx, TSprite& sprite, int x, int y, int pitch, uint16_t background = 0x0000)
{
	const int w = sprite.width();
	const int h = sprite.height();
	const int radius = pitch / 2 - 1 > 0 ? pitch / 2 - 1 : 0;

	gfx.fillRect(x, y, w * pitch, h * pitch, background);
	for (int sy = 0; sy < h; sy++)
	{
		for (int sx = 0; sx < w; sx++)
		{
			const uint16_t c = sprite.readPixel(sx, sy);
			gfx.fillCircle(x + sx * pitch + pitch / 2, y + sy * pitch + pitch / 2, radius, c);
		}
	}
}
