// sketch.h
// author: vishalpaudel
// 2024-04-04
// Note: A data structure wrapper for a bunch of Vector2 with an index

#ifndef FOURIER_SERIES_SKETCH_H
#define FOURIER_SERIES_SKETCH_H

#include "raylib.h"

struct Sketch {
  Vector2 *vertices;
  int index; // of the latest vertex, -1 when the sketch is empty

  bool connectFirstLast; //
};

struct Sketch createSketch();

bool freeSketch(struct Sketch *sketch);

void clearSketch(struct Sketch *sketch);

void updateSketch(struct Sketch *sketch, Vector2 newPoint);

// size of the box, centered on (0, 0), that the sketch fits in
Vector2 sketchSize(const struct Sketch *sketch);

void drawSketch(const struct Sketch *sketch, Camera2D camera, float width,
                Color color);

#endif // FOURIER_SERIES_SKETCH_H
