// trails.h
// Note: The path of the end of the last cycloid, the 2nd last, the 3rd last and
// so on. All of a path is known from the fourier coefficients, so it is found
// at once, and then drawn either whole or only up to where the cycloids are.

#ifndef FOURIER_SERIES_TRAILS_H
#define FOURIER_SERIES_TRAILS_H

#include "cycloid.h"
#include "raylib.h"

struct Trails {
  int count;
  // points[0] is the path of the last cycloid, points[1] of the 2nd last, ...
  Vector2 *points[MAX_TRAILS];

  // where the first `summed` cycloids together are. Kept, so that changing the
  // number of cycloids only has to add or remove a few
  int summed;
  double *x;
  double *y;

  double *cosines;
  double *sines;
};

struct Trails createTrails();

bool freeTrails(struct Trails *trails);

// has to be called when the cycloids have new sizes or angles
void resetTrails(struct Trails *trails);

// finds the paths of the last `count` cycloids
void updateTrails(struct Trails *trails, const struct Cycloid *cycloid,
                  int count);

// draws the paths, from `traced` ago up to the present time of the cycloid. The
// whole path when `traced` is 1
void drawTrails(const struct Trails *trails, const struct Cycloid *cycloid,
                double traced, Camera2D camera, float width);

#endif // FOURIER_SERIES_TRAILS_H
