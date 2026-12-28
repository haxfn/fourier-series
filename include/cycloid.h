// cycloid.h
// author: vishalpaudel
// 2024-04-05
// Note: A cycloid is a custom structure representing data of a collection of
// circles

#ifndef FOURIER_SERIES_CYCLOID_H
#define FOURIER_SERIES_CYCLOID_H

#include "constants.h"
#include "raylib.h"

struct Cycloid {
  int numCycles; // how many of the MAX_CYCLOIDS circles are in use
  Vector2 center;

  // circle `i` starts at angle startThetas[i] and turns omegas[i] times while
  // the time goes from 0 to 1
  double *radius;
  double *startThetas;
  int *omegas;

  double time; // from 0 to 1, then again from 0

  Vector2 *outerPoints; // where each circle ends, and the next one is centered
};

struct Cycloid createCycloid(int numCycles, Vector2 center);

bool freeCycloid(struct Cycloid *cycloid);

// moves the time ahead, and all the circles with it
void updateCycloid(struct Cycloid *cycloid, double deltaTime);

void drawCycloid(const struct Cycloid *cycloid, Camera2D camera, float width,
                 Color circleColor, Color armColor);

#endif // FOURIER_SERIES_CYCLOID_H
