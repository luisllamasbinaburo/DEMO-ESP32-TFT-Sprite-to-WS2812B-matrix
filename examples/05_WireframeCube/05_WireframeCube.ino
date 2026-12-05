/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the MIT License. See LICENSE in the project root.
****************************************************/

// Render a rotating 3D wireframe at 64x64, then shrink it to the 16x16 matrix with an
// area average. Averaging works as anti-aliasing: a thin line that covers part of a LED
// lights it partially, so the shape still reads at very low resolution.
// Press button A to switch between a cube and the Utah teapot.

#include <M5Unified.h>
#include <FastLED.h>
#include <SpriteToLedMatrix.h>

#include "teapot.h"

const uint8_t LED_DATA_PIN = 26;
const uint8_t MATRIX_WIDTH = 16;
const uint8_t MATRIX_HEIGHT = 16;
const uint16_t NUM_LEDS = MATRIX_WIDTH * MATRIX_HEIGHT;
const uint8_t LED_BRIGHTNESS = 20;

const int RENDER_SIZE = 64;              // render resolution (4x the matrix)
const float CAMERA_DISTANCE = 5.0f;      // distance from the camera to the model centre
const float FOCAL_LENGTH = 85.0f;        // perspective zoom, in pixels
const float PITCH_DEG = -25.0f;          // camera looks slightly from above
const float YAW_STEP_DEG = 3.0f;         // rotation per frame
const uint16_t LINE_COLOR = TFT_WHITE;

// A wireframe model: vertices (x, y, z) and edges (pairs of vertex indices)
struct Model
{
	const float* vertices;
	uint16_t vertexCount;
	const uint16_t* edges;
	uint16_t edgeCount;
	float scale;
};

const float CUBE_VERTICES[8 * 3] = {
	-1, -1, -1,   1, -1, -1,   1,  1, -1,  -1,  1, -1,
	-1, -1,  1,   1, -1,  1,   1,  1,  1,  -1,  1,  1,
};
const uint16_t CUBE_EDGES[12 * 2] = {
	0, 1,  1, 2,  2, 3,  3, 0,   // back face
	4, 5,  5, 6,  6, 7,  7, 4,   // front face
	0, 4,  1, 5,  2, 6,  3, 7,   // sides
};

const Model MODELS[] = {
	{ CUBE_VERTICES, 8, CUBE_EDGES, 12, 1.0f },
	{ TEAPOT_VERTICES, TEAPOT_VERTEX_COUNT, TEAPOT_EDGES, TEAPOT_EDGE_COUNT, 0.85f },
};
const int MODEL_COUNT = sizeof(MODELS) / sizeof(MODELS[0]);

CRGB leds[NUM_LEDS];
LedMatrix matrix(leds, MATRIX_WIDTH, MATRIX_HEIGHT, LedLayout::ColumnSerpentine);

M5Canvas screen(&M5.Display);
M5Canvas render(&M5.Display);      // 64x64 high resolution render
M5Canvas ledSprite(&M5.Display);   // 16x16 downscaled image

int currentModel = 0;
float yawDeg = 0;

// Rotate a vertex (yaw around Y, then pitch around X) and project it to the render sprite.
void project(const float* v, float scale, float sinYaw, float cosYaw, float sinPitch, float cosPitch, int16_t& sx, int16_t& sy)
{
	const float x = v[0] * scale, y = v[1] * scale, z = v[2] * scale;

	const float x1 = x * cosYaw + z * sinYaw;
	const float z1 = -x * sinYaw + z * cosYaw;

	const float y2 = y * cosPitch - z1 * sinPitch;
	const float z2 = y * sinPitch + z1 * cosPitch;

	const float depth = z2 + CAMERA_DISTANCE;
	sx = RENDER_SIZE / 2 + FOCAL_LENGTH * x1 / depth;
	sy = RENDER_SIZE / 2 - FOCAL_LENGTH * y2 / depth;
}

void drawModel(const Model& model)
{
	const float yaw = yawDeg * DEG_TO_RAD, pitch = PITCH_DEG * DEG_TO_RAD;
	const float sinYaw = sin(yaw), cosYaw = cos(yaw);
	const float sinPitch = sin(pitch), cosPitch = cos(pitch);

	render.fillSprite(TFT_BLACK);
	for (uint16_t i = 0; i < model.edgeCount; i++)
	{
		int16_t x0, y0, x1, y1;
		project(&model.vertices[model.edges[i * 2] * 3], model.scale, sinYaw, cosYaw, sinPitch, cosPitch, x0, y0);
		project(&model.vertices[model.edges[i * 2 + 1] * 3], model.scale, sinYaw, cosYaw, sinPitch, cosPitch, x1, y1);
		render.drawLine(x0, y0, x1, y1, LINE_COLOR);
	}
}

void setup()
{
	M5.begin();
	M5.Display.setRotation(0);

	FastLED.addLeds<WS2812B, LED_DATA_PIN, GRB>(leds, NUM_LEDS).setCorrection(TypicalSMD5050);
	FastLED.setBrightness(LED_BRIGHTNESS);

	screen.setColorDepth(16);
	screen.createSprite(M5.Display.width(), M5.Display.height());

	render.setColorDepth(16);
	render.createSprite(RENDER_SIZE, RENDER_SIZE);

	ledSprite.setColorDepth(16);
	ledSprite.createSprite(MATRIX_WIDTH, MATRIX_HEIGHT);
}

void loop()
{
	M5.update();
	if (M5.BtnA.wasPressed()) currentModel = (currentModel + 1) % MODEL_COUNT;

	yawDeg += YAW_STEP_DEG;
	if (yawDeg >= 360) yawDeg -= 360;

	drawModel(MODELS[currentModel]);
	ImageScaling::Average(render, ledSprite);

	// Top: the 64x64 render at 2x. Bottom: the 16x16 result as LEDs
	screen.fillSprite(TFT_BLACK);
	ImageScaling::IntegerScale(render, screen, 2, (screen.width() - RENDER_SIZE * 2) / 2, 4);
	drawLedPreview(screen, ledSprite, (screen.width() - MATRIX_WIDTH * 6) / 2, 140, 6);
	screen.pushSprite(0, 0);

	matrix.copyFrom(ledSprite);
	FastLED.show();
}
