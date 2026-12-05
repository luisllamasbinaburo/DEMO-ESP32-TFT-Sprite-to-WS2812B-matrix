/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the MIT License. See LICENSE in the project root.
****************************************************/

#pragma once

#include <stdint.h>
#include "Rgb565.h"

// Resize one sprite into another. All functions are templates, so they work with any
// sprite class that has width(), height(), readPixel(x, y) (RGB565) and drawPixel / fillRect.
//
// - Average:         downscale. Every destination pixel is the area-weighted mean of the
//                    source pixels it covers. Best quality for shrinking (no aliasing).
// - NearestNeighbor: up or down. Picks one source pixel. Fast, blocky, aliases when shrinking.
// - Bilinear:        upscale. Blends the 4 nearest source pixels. Smooth.
// - IntegerScale:    upscale by an integer factor drawing solid blocks. Fastest; good for
//                    previewing a small sprite on the screen.
class ImageScaling
{
public:
	template <typename TSrc, typename TDst>
	static void Average(TSrc& src, TDst& dst)
	{
		const float srcW = src.width();
		const float srcH = src.height();
		const int dstW = dst.width();
		const int dstH = dst.height();

		const float ratioX = srcW / dstW;
		const float ratioY = srcH / dstH;
		const float area = ratioX * ratioY;

		for (int dy = 0; dy < dstH; dy++)
		{
			// Source rectangle covered by this destination row: [y0, y1)
			const float y0 = dy * ratioY;
			const float y1 = (dy + 1) * ratioY;

			for (int dx = 0; dx < dstW; dx++)
			{
				const float x0 = dx * ratioX;
				const float x1 = (dx + 1) * ratioX;

				float r = 0, g = 0, b = 0;
				for (int sy = (int)y0; sy < y1 && sy < srcH; sy++)
				{
					// Fraction of this source row inside the rectangle
					const float wy = min_(sy + 1.0f, y1) - max_((float)sy, y0);

					for (int sx = (int)x0; sx < x1 && sx < srcW; sx++)
					{
						const float wx = min_(sx + 1.0f, x1) - max_((float)sx, x0);
						const float w = wx * wy;

						const uint16_t c = src.readPixel(sx, sy);
						r += Rgb565::red(c) * w;
						g += Rgb565::green(c) * w;
						b += Rgb565::blue(c) * w;
					}
				}

				dst.drawPixel(dx, dy, Rgb565::pack(toByte(r / area), toByte(g / area), toByte(b / area)));
			}
		}
	}

	template <typename TSrc, typename TDst>
	static void NearestNeighbor(TSrc& src, TDst& dst)
	{
		const int srcW = src.width();
		const int srcH = src.height();
		const int dstW = dst.width();
		const int dstH = dst.height();

		for (int dy = 0; dy < dstH; dy++)
		{
			const int sy = dy * srcH / dstH;
			for (int dx = 0; dx < dstW; dx++)
			{
				const int sx = dx * srcW / dstW;
				dst.drawPixel(dx, dy, (uint16_t)src.readPixel(sx, sy));
			}
		}
	}

	template <typename TSrc, typename TDst>
	static void Bilinear(TSrc& src, TDst& dst)
	{
		const int srcW = src.width();
		const int srcH = src.height();
		const int dstW = dst.width();
		const int dstH = dst.height();

		for (int dy = 0; dy < dstH; dy++)
		{
			// Map pixel centres, then clamp to the source edges
			float gy = (dy + 0.5f) * srcH / dstH - 0.5f;
			gy = clamp_(gy, 0.0f, srcH - 1.0f);
			const int y0 = (int)gy;
			const int y1 = y0 + 1 < srcH ? y0 + 1 : y0;
			const float ty = gy - y0;

			for (int dx = 0; dx < dstW; dx++)
			{
				float gx = (dx + 0.5f) * srcW / dstW - 0.5f;
				gx = clamp_(gx, 0.0f, srcW - 1.0f);
				const int x0 = (int)gx;
				const int x1 = x0 + 1 < srcW ? x0 + 1 : x0;
				const float tx = gx - x0;

				const uint16_t c00 = src.readPixel(x0, y0);
				const uint16_t c10 = src.readPixel(x1, y0);
				const uint16_t c01 = src.readPixel(x0, y1);
				const uint16_t c11 = src.readPixel(x1, y1);

				const uint8_t r = toByte(lerp2D(Rgb565::red(c00), Rgb565::red(c10), Rgb565::red(c01), Rgb565::red(c11), tx, ty));
				const uint8_t g = toByte(lerp2D(Rgb565::green(c00), Rgb565::green(c10), Rgb565::green(c01), Rgb565::green(c11), tx, ty));
				const uint8_t b = toByte(lerp2D(Rgb565::blue(c00), Rgb565::blue(c10), Rgb565::blue(c01), Rgb565::blue(c11), tx, ty));

				dst.drawPixel(dx, dy, Rgb565::pack(r, g, b));
			}
		}
	}

	// Draw src into dst at (dstX, dstY), every source pixel as a factor x factor block.
	template <typename TSrc, typename TDst>
	static void IntegerScale(TSrc& src, TDst& dst, int factor, int dstX = 0, int dstY = 0)
	{
		const int srcW = src.width();
		const int srcH = src.height();

		for (int sy = 0; sy < srcH; sy++)
		{
			for (int sx = 0; sx < srcW; sx++)
			{
				dst.fillRect(dstX + sx * factor, dstY + sy * factor, factor, factor, (uint16_t)src.readPixel(sx, sy));
			}
		}
	}

private:
	static float min_(float a, float b) { return a < b ? a : b; }
	static float max_(float a, float b) { return a > b ? a : b; }
	static float clamp_(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
	static uint8_t toByte(float v) { return v <= 0 ? 0 : (v >= 255 ? 255 : (uint8_t)(v + 0.5f)); }

	static float lerp1D(float s, float e, float t) { return s + (e - s) * t; }
	static float lerp2D(float c00, float c10, float c01, float c11, float tx, float ty)
	{
		return lerp1D(lerp1D(c00, c10, tx), lerp1D(c01, c11, tx), ty);
	}
};
