// Minimal M5Unified / M5GFX API for the PC simulator: an RGB565 canvas in RAM for the display
// and the sprites, and buttons driven by a script.
#pragma once

#include "Arduino.h"
#include <vector>

#define TFT_BLACK     0x0000
#define TFT_NAVY      0x000F
#define TFT_DARKGREEN 0x03E0
#define TFT_RED       0xF800
#define TFT_GREEN     0x07E0
#define TFT_CYAN      0x07FF
#define TFT_ORANGE    0xFDA0
#define TFT_WHITE     0xFFFF
#define TFT_BLUE      0x001F
#define TFT_YELLOW    0xFFE0
#define TFT_MAGENTA   0xF81F

class SimGfx
{
public:
	SimGfx() {}
	SimGfx(int w, int h) { resize(w, h); }

	int width() const { return _w; }
	int height() const { return _h; }

	void setRotation(int) {}
	void setColorDepth(int) {}

	static uint16_t color565(uint8_t r, uint8_t g, uint8_t b)
	{
		return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
	}

	void fillScreen(uint32_t c) { std::fill(_px.begin(), _px.end(), (uint16_t)c); }
	void fillSprite(uint32_t c) { fillScreen(c); }

	void drawPixel(int x, int y, uint32_t c)
	{
		if (x >= 0 && y >= 0 && x < _w && y < _h) _px[y * _w + x] = (uint16_t)c;
	}

	uint16_t readPixel(int x, int y) const
	{
		return (x >= 0 && y >= 0 && x < _w && y < _h) ? _px[y * _w + x] : 0;
	}

	void fillRect(int x, int y, int w, int h, uint32_t c)
	{
		for (int j = y; j < y + h; j++)
			for (int i = x; i < x + w; i++) drawPixel(i, j, c);
	}

	void drawRect(int x, int y, int w, int h, uint32_t c)
	{
		for (int i = x; i < x + w; i++) { drawPixel(i, y, c); drawPixel(i, y + h - 1, c); }
		for (int j = y; j < y + h; j++) { drawPixel(x, j, c); drawPixel(x + w - 1, j, c); }
	}

	void fillCircle(int cx, int cy, int r, uint32_t c)
	{
		for (int dy = -r; dy <= r; dy++)
			for (int dx = -r; dx <= r; dx++)
				if (dx * dx + dy * dy <= r * r + r) drawPixel(cx + dx, cy + dy, c);
	}

	void drawLine(int x0, int y0, int x1, int y1, uint32_t c)
	{
		// Bresenham
		int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
		int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
		int err = dx + dy;
		while (true)
		{
			drawPixel(x0, y0, c);
			if (x0 == x1 && y0 == y1) break;
			int e2 = 2 * err;
			if (e2 >= dy) { err += dy; x0 += sx; }
			if (e2 <= dx) { err += dx; y0 += sy; }
		}
	}

	void pushImage(int x, int y, int w, int h, const uint16_t* data)
	{
		for (int j = 0; j < h; j++)
			for (int i = 0; i < w; i++) drawPixel(x + i, y + j, data[j * w + i]);
	}

	const std::vector<uint16_t>& pixels() const { return _px; }

protected:
	void resize(int w, int h) { _w = w; _h = h; _px.assign(w * h, 0); }

	int _w = 0, _h = 0;
	std::vector<uint16_t> _px;
};

class M5Canvas : public SimGfx
{
public:
	explicit M5Canvas(SimGfx* parent = nullptr) : _parent(parent) {}

	bool createSprite(int w, int h) { resize(w, h); return true; }

	void pushSprite(int x, int y)
	{
		if (!_parent) return;
		for (int j = 0; j < _h; j++)
			for (int i = 0; i < _w; i++) _parent->drawPixel(x + i, y + j, _px[j * _w + i]);
	}

private:
	SimGfx* _parent;
};

struct SimButton
{
	bool pending = false;   // set by the simulator script, consumed by update()
	bool pressed = false;
	bool wasPressed() const { return pressed; }
};

class SimM5
{
public:
	SimGfx Display{ 135, 240 };   // M5StickC Plus, portrait
	SimButton BtnA, BtnB;

	void begin() {}
	void update()
	{
		BtnA.pressed = BtnA.pending; BtnA.pending = false;
		BtnB.pressed = BtnB.pending; BtnB.pending = false;
	}
};

inline SimM5 M5;
