// sketch.c
// author: vishalpaudel
// 2024-04-04
// Note: A data structure wrapper for a bunch of Vector2 with an index

#include "../include/sketch.h"

#include "math.h"
#include "stdbool.h"
#include "stdlib.h"

#include "raymath.h"

#include "../include/constants.h"
#include "../include/lines.h"
#include "../include/view.h"

struct Sketch createSketch() {
  struct Sketch sketch;
  sketch.vertices = calloc(MAX_VERTICES, sizeof(Vector2));
  sketch.index = -1;
  sketch.connectFirstLast = false;

  return sketch;
}

bool freeSketch(struct Sketch *sketch) {
  free(sketch->vertices);
  sketch->vertices = NULL;
  sketch->index = -1;

  return true;
}

void clearSketch(struct Sketch *sketch) { sketch->index = -1; }

void updateSketch(struct Sketch *sketch, Vector2 newPoint) {
  // a full sketch keeps what it has, and does not start over on top of itself
  if (sketch->index + 1 >= MAX_VERTICES)
    return;

  if (sketch->index < 0 ||
      Vector2Distance(newPoint, sketch->vertices[sketch->index]) >
          DELTA_VERTICES) {
    sketch->index += 1;
    sketch->vertices[sketch->index] = newPoint;
  }
}

Vector2 sketchSize(const struct Sketch *sketch) {
  Vector2 size = {0, 0};
  for (int i = 0; i <= sketch->index; i++) {
    size.x = fmaxf(size.x, 2.0f * fabsf(sketch->vertices[i].x));
    size.y = fmaxf(size.y, 2.0f * fabsf(sketch->vertices[i].y));
  }
  return size;
}

void drawSketch(const struct Sketch *sketch, Camera2D camera, float width,
                Color color) {
  if (sketch->index < 1)
    return;

  beginLine(sketch->connectFirstLast, width, color);
  for (int i = 0; i <= sketch->index; i++)
    addLinePoint(toScreen(sketch->vertices[i], camera));
  endLine();
}
