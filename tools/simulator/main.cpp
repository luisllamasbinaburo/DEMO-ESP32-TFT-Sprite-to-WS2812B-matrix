// PC simulator: compiles one example sketch (SKETCH_FILE) against fake Arduino / M5Unified /
// FastLED headers, runs it with a scripted button sequence and records an animated GIF with
// the M5StickC Plus screen on the left and the 16x16 LED matrix on the right.
//
// Usage: <example>_sim <output.gif>

#include "fake/Arduino.h"
#include "fake/FastLED.h"
#include "fake/M5Unified.h"
#include "GifWriter.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

// The real sketch: setup(), loop() and its globals (including `matrix`)
#include SKETCH_FILE

namespace
{
	struct ButtonEvent { uint32_t timeMs; char button; };

	struct Script
	{
		uint32_t durationMs;
		std::vector<ButtonEvent> events;
		int recordEvery = 1;    // keep 1 of every N frames, to keep the GIF small
	};

	// One script per example: how long to record and when to press the buttons
	Script scriptFor(const std::string& name)
	{
		if (name == "01_Basic") return { 200, {} };
		if (name == "02_Shapes") return { 6400, {} };
		if (name == "03_Sprite") return { 1800, {} };
		if (name == "04_Scaling") return { 3000, { { 1500, 'A' } } };
		if (name == "05_WireframeCube") return { 9600, { { 4800, 'A' } }, 2 };
		if (name == "06_Fire") return { 9000, { { 3000, 'B' }, { 5600, 'B' }, { 7600, 'A' } }, 2 };
		return { 3000, {} };
	}

	const uint32_t DEFAULT_FRAME_MS = 40;   // for loops without delay()

	// ---- Composite image (RGB888) --------------------------------------------------------
	const int IMG_W = 500, IMG_H = 340;
	const uint32_t BACKGROUND = 0x161B22;
	const uint32_t BODY = 0xF06A22, BODY_DARK = 0xC9541A, BEZEL = 0x111111;
	const uint32_t PANEL = 0x0B0B0B, LED_OFF = 0x262626;

	const int BODY_X = 20, BODY_Y = 20, BODY_W = 157, BODY_H = 300;
	const int SCREEN_X = BODY_X + 11, SCREEN_Y = BODY_Y + 14;
	const int PANEL_X = 208, PANEL_Y = 34, LED_PITCH = 17, PANEL_BORDER = 8;

	struct Image
	{
		std::vector<uint32_t> px = std::vector<uint32_t>(IMG_W * IMG_H, BACKGROUND);

		void set(int x, int y, uint32_t c) { if (x >= 0 && y >= 0 && x < IMG_W && y < IMG_H) px[y * IMG_W + x] = c; }
		uint32_t get(int x, int y) const { return px[y * IMG_W + x]; }

		void roundRect(int x, int y, int w, int h, int r, uint32_t c)
		{
			for (int j = 0; j < h; j++)
				for (int i = 0; i < w; i++)
				{
					int dx = i < r ? r - i : (i >= w - r ? i - (w - r - 1) : 0);
					int dy = j < r ? r - j : (j >= h - r ? j - (h - r - 1) : 0);
					if (dx * dx + dy * dy <= r * r) set(x + i, y + j, c);
				}
		}
	};

	uint32_t rgb565to888(uint16_t c)
	{
		uint32_t r = (c >> 11) & 0x1F, g = (c >> 5) & 0x3F, b = c & 0x1F;
		return (((r << 3) | (r >> 2)) << 16) | (((g << 2) | (g >> 4)) << 8) | ((b << 3) | (b >> 2));
	}

	Image composeFrame()
	{
		Image img;

		// M5StickC Plus body, screen and the big front button
		img.roundRect(BODY_X, BODY_Y, BODY_W, BODY_H, 18, BODY);
		img.roundRect(SCREEN_X - 4, SCREEN_Y - 4, 135 + 8, 240 + 8, 6, BEZEL);
		img.roundRect(BODY_X + 38, BODY_Y + BODY_H - 34, BODY_W - 76, 20, 8, BODY_DARK);
		for (int y = 0; y < M5.Display.height(); y++)
			for (int x = 0; x < M5.Display.width(); x++)
				img.set(SCREEN_X + x, SCREEN_Y + y, rgb565to888(M5.Display.readPixel(x, y)));

		// LED matrix: read every LED back through the sketch's own mapping
		const int panelSize = matrix.width() * LED_PITCH + 2 * PANEL_BORDER;
		img.roundRect(PANEL_X, PANEL_Y, panelSize, panelSize, 6, PANEL);

		std::vector<float> glow(IMG_W * IMG_H * 3, 0.0f);
		for (int ly = 0; ly < matrix.height(); ly++)
		{
			for (int lx = 0; lx < matrix.width(); lx++)
			{
				const CRGB c = matrix.getPixel(lx, ly);
				const int cx = PANEL_X + PANEL_BORDER + lx * LED_PITCH + LED_PITCH / 2;
				const int cy = PANEL_Y + PANEL_BORDER + ly * LED_PITCH + LED_PITCH / 2;
				const bool off = c.r + c.g + c.b < 12;

				for (int dy = -12; dy <= 12; dy++)
					for (int dx = -12; dx <= 12; dx++)
					{
						const float d = std::sqrt((float)(dx * dx + dy * dy));
						const int x = cx + dx, y = cy + dy;
						if (x < 0 || y < 0 || x >= IMG_W || y >= IMG_H) continue;
						if (d <= 6.0f)
						{
							img.set(x, y, off ? LED_OFF : ((uint32_t)c.r << 16 | (uint32_t)c.g << 8 | c.b));
						}
						else if (!off && d < 12.0f)
						{
							const float k = 0.35f * (1.0f - (d - 6.0f) / 6.0f);
							float* g = &glow[(y * IMG_W + x) * 3];
							g[0] += c.r * k; g[1] += c.g * k; g[2] += c.b * k;
						}
					}
			}
		}

		// Add the halo on top of the dark panel (only where there is no LED core)
		for (int y = PANEL_Y; y < PANEL_Y + panelSize; y++)
			for (int x = PANEL_X; x < PANEL_X + panelSize; x++)
			{
				const float* g = &glow[(y * IMG_W + x) * 3];
				if (g[0] + g[1] + g[2] <= 0) continue;
				const uint32_t base = img.get(x, y);
				if (base != PANEL && base != BACKGROUND) continue;
				const int r = std::min(255, (int)(((base >> 16) & 0xFF) + g[0]));
				const int gg = std::min(255, (int)(((base >> 8) & 0xFF) + g[1]));
				const int b = std::min(255, (int)((base & 0xFF) + g[2]));
				img.set(x, y, (r << 16) | (gg << 8) | b);
			}

		return img;
	}

	// ---- GIF output with an adaptive 256-colour palette ----------------------------------
	void writeGif(const char* path, const std::vector<Image>& frames, const std::vector<uint32_t>& delaysMs)
	{
		// Histogram on a 4-4-4 grid, keeping the mean colour of each bin
		struct Bin { uint64_t r = 0, g = 0, b = 0, n = 0; };
		std::vector<Bin> bins(4096);
		auto binOf = [](uint32_t c) { return ((c >> 20) & 0xF) << 8 | ((c >> 12) & 0xF) << 4 | ((c >> 4) & 0xF); };
		for (const auto& f : frames)
			for (uint32_t c : f.px)
			{
				Bin& b = bins[binOf(c)];
				b.r += (c >> 16) & 0xFF; b.g += (c >> 8) & 0xFF; b.b += c & 0xFF; b.n++;
			}

		// Fixed UI colours get exact palette entries, so the background is the same in every GIF
		const std::vector<uint32_t> reserved = { BACKGROUND, BODY, BODY_DARK, BEZEL, PANEL, LED_OFF, 0x000000, 0xFFFFFF };

		std::vector<int> order;
		for (int i = 0; i < 4096; i++) if (bins[i].n) order.push_back(i);
		std::sort(order.begin(), order.end(), [&](int a, int b) { return bins[a].n > bins[b].n; });
		if (order.size() > 256 - reserved.size()) order.resize(256 - reserved.size());

		std::vector<uint32_t> palette = reserved;
		for (int i : order)
		{
			const Bin& b = bins[i];
			palette.push_back((uint32_t)(b.r / b.n) << 16 | (uint32_t)(b.g / b.n) << 8 | (uint32_t)(b.b / b.n));
		}

		// Map every bin to its nearest palette colour
		std::map<uint32_t, uint8_t> exact;
		for (size_t i = 0; i < reserved.size(); i++) exact[reserved[i]] = (uint8_t)i;

		std::vector<uint8_t> lut(4096, 0);
		for (int i = 0; i < 4096; i++)
		{
			const int r = ((i >> 8) & 0xF) * 17, g = ((i >> 4) & 0xF) * 17, b = (i & 0xF) * 17;
			int best = 0; long bestD = 1L << 30;
			for (size_t p = 0; p < palette.size(); p++)
			{
				const int dr = r - (int)((palette[p] >> 16) & 0xFF), dg = g - (int)((palette[p] >> 8) & 0xFF), db = b - (int)(palette[p] & 0xFF);
				const long d = 3L * dr * dr + 4L * dg * dg + 2L * db * db;
				if (d < bestD) { bestD = d; best = (int)p; }
			}
			lut[i] = (uint8_t)best;
		}

		GifWriter gif;
		if (!gif.Open(path, IMG_W, IMG_H, 1, palette)) { printf("Cannot write %s\n", path); return; }
		std::vector<uint8_t> idx(IMG_W * IMG_H);
		for (size_t f = 0; f < frames.size(); f++)
		{
			for (size_t i = 0; i < idx.size(); i++)
			{
				const uint32_t c = frames[f].px[i];
				auto it = exact.find(c);
				idx[i] = it != exact.end() ? it->second : lut[binOf(c)];
			}
			gif.AddFrame(idx, std::max(2, (int)(delaysMs[f] / 10)));
		}
		gif.Close();
		printf("%s: %zu frames, %zu colours\n", path, frames.size(), palette.size());
	}
}

int main(int argc, char** argv)
{
	const char* out = argc > 1 ? argv[1] : EXAMPLE_NAME ".gif";
	const Script script = scriptFor(EXAMPLE_NAME);

	std::vector<Image> frames;
	std::vector<uint32_t> delays;
	size_t nextEvent = 0;
	long loopCount = 0;

	setup();
	while (millis() < script.durationMs)
	{
		while (nextEvent < script.events.size() && millis() >= script.events[nextEvent].timeMs)
		{
			(script.events[nextEvent].button == 'A' ? M5.BtnA : M5.BtnB).pending = true;
			nextEvent++;
		}

		sim::delayedThisLoop() = 0;
		loop();
		if (sim::delayedThisLoop() == 0) delay(DEFAULT_FRAME_MS);

		// Skipped frames add their time to the last recorded one
		if (loopCount++ % script.recordEvery != 0)
		{
			if (!delays.empty()) delays.back() += sim::delayedThisLoop();
			continue;
		}

		// Merge identical consecutive frames (static examples) into one longer frame
		Image img = composeFrame();
		if (!frames.empty() && frames.back().px == img.px) delays.back() += sim::delayedThisLoop();
		else { frames.push_back(std::move(img)); delays.push_back(sim::delayedThisLoop()); }
	}

	writeGif(out, frames, delays);
	return 0;
}
