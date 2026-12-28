// trails.h
// Note: The path of the end of the last cycloid, the 2nd last, the 3rd last and
// so on. All of a path is known from the fourier coefficients, so it is found
// at once.

#ifndef FOURIER_SERIES_TRAILS_H
#define FOURIER_SERIES_TRAILS_H

#include "cycloid.h"
#include "raylib.h"

struct Trails {
  int cycloids; // how many there are, up to the last one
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

// draws one path, all of it. `count` is how many are drawn together
void drawTrail(const struct Trails *trails, int trail, int count,
               Camera2D camera, float width);

// draws the last `count` paths, all of them
void drawTrails(const struct Trails *trails, int count, Camera2D camera,
                float width);

// The rest is shared with ink.c, which draws parts of paths

// how many trails there are to draw out of `wanted`. The first cycloid does not
// move, so it leaves none
int trailCount(int cycloids, int wanted);

float trailOpacity(int trail, int count);

float trailWidth(int trail, float width);

// this many points can be taken at once
int trailStep(int cycloids);

// Adds to a line what is between `start` and `end`, without the end of it.
// `until` is how much of that to add, from 0 to 1. All in screen coordinates
void addTrailCurve(Vector2 before, Vector2 start, Vector2 end, Vector2 after,
                   float until);

#endif // FOURIER_SERIES_TRAILS_H
