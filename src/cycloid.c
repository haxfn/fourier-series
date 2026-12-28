// cycloid.c
// author: vishalpaudel
// 2024-04-05
// Note: A cycloid is a custom structure representing data of a collection of
// circles

#include "../include/cycloid.h"

#include "raymath.h"

#include "../include/constants.h"
#include "../include/lines.h"
#include "../include/view.h"

#include "math.h"
#include "stdbool.h"
#include "stdlib.h"

struct Cycloid createCycloid(int numCycles, Vector2 center) {
  struct Cycloid newCycloid;

  newCycloid.numCycles = numCycles;
  newCycloid.center = center;
  newCycloid.time = 0;

  newCycloid.radius = calloc(MAX_CYCLOIDS, sizeof(double));
  newCycloid.startThetas = calloc(MAX_CYCLOIDS, sizeof(double));
  newCycloid.omegas = calloc(MAX_CYCLOIDS, sizeof(int));
  newCycloid.outerPoints = calloc(MAX_CYCLOIDS, sizeof(Vector2));

  for (int k = 0; k < MAX_CYCLOIDS; k++) {
    // if index is odd then number should be +ve
    // so for example [0, 1, -1, 2, -2 ...]
    int sign = (2 * (k % 2) - 1);
    int value = (k + 1) / 2;
    newCycloid.omegas[k] = sign * value;
  }

  return newCycloid;
}

bool freeCycloid(struct Cycloid *cycloid) {
  free(cycloid->radius);
  cycloid->radius = NULL;

  free(cycloid->startThetas);
  cycloid->startThetas = NULL;

  free(cycloid->omegas);
  cycloid->omegas = NULL;

  free(cycloid->outerPoints);
  cycloid->outerPoints = NULL;

  return true;
}

void updateCycloid(struct Cycloid *cycloid, double deltaTime) {
  // every circle turns a whole number of times, so nothing jumps when the time
  // goes back to 0
  cycloid->time += deltaTime;
  cycloid->time -= floor(cycloid->time);

  double x = cycloid->center.x, y = cycloid->center.y;
  for (int i = 0; i < cycloid->numCycles; i++) {
    double theta =
        cycloid->startThetas[i] + 2 * PI * cycloid->omegas[i] * cycloid->time;
    x += cycloid->radius[i] * cos(theta);
    y += cycloid->radius[i] * sin(theta);
    cycloid->outerPoints[i] = (Vector2){(float)x, (float)y};
  }
}

void drawCycloid(const struct Cycloid *cycloid, Camera2D camera, float width,
                 Color circleColor, Color armColor) {
  // the first circle does not turn (omega is 0), it only moves the center of
  // the drawing, so start from where it ends
  for (int i = 1; i < cycloid->numCycles; i++) {
    float radius = (float)cycloid->radius[i] * camera.zoom;
    if (radius < width)
      continue;
    drawCircleLine(toScreen(cycloid->outerPoints[i - 1], camera),
                   radius, width, circleColor);
  }

  // draw the lines connecting the centers
  beginLine(false, 1.5f * width, armColor);
  for (int i = 0; i < cycloid->numCycles; i++)
    addLinePoint(toScreen(cycloid->outerPoints[i], camera));
  endLine();
}
