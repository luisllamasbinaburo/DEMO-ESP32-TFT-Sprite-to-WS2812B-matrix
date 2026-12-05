// Minimal Arduino API for the PC simulator: a virtual clock, random() and a few macros.
#pragma once

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>

#ifndef PI
#define PI 3.14159265358979323846
#endif
#define DEG_TO_RAD 0.017453292519943295
#define constrain(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

using std::sin;
using std::cos;
using std::floor;

namespace sim
{
	// Virtual time. delay() advances it instead of sleeping.
	inline uint32_t& clockMs() { static uint32_t t = 0; return t; }
	inline uint32_t& delayedThisLoop() { static uint32_t t = 0; return t; }
	inline uint32_t& rng() { static uint32_t s = 12345; return s; }
}

inline uint32_t millis() { return sim::clockMs(); }
inline void delay(uint32_t ms) { sim::clockMs() += ms; sim::delayedThisLoop() += ms; }

// Deterministic generator so the GIFs are reproducible
inline long random(long max)
{
	uint32_t& s = sim::rng();
	s = s * 1664525u + 1013904223u;
	return max > 0 ? (long)((s >> 8) % (uint32_t)max) : 0;
}
inline long random(long min, long max) { return min + random(max - min); }
