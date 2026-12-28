// trails.c
// Note: The path of the end of the last cycloid, the 2nd last, the 3rd last and
// so on. All of a path is known from the fourier coefficients, so it is found
// at once, and then drawn either whole or only up to where the cycloids are.

#include "../include/trails.h"

#include "raymath.h"

#include "../include/lines.h"
#include "../include/view.h"

#include "math.h"
#include "stdlib.h"
#include "string.h"

struct Trails createTrails() {
  struct Trails trails = {0};

  for (int i = 0; i < MAX_TRAILS; i++)
    trails.points[i] = calloc(TRAIL_POINTS, sizeof(Vector2));

  trails.x = malloc(TRAIL_POINTS * sizeof(double));
  trails.y = malloc(TRAIL_POINTS * sizeof(double));
  resetTrails(&trails);

  trails.cosines = malloc(TRAIL_POINTS * sizeof(double));
  trails.sines = malloc(TRAIL_POINTS * sizeof(double));
  for (int m = 0; m < TRAIL_POINTS; m++) {
    trails.cosines[m] = cos(2 * PI * m / TRAIL_POINTS);
    trails.sines[m] = sin(2 * PI * m / TRAIL_POINTS);
  }

  return trails;
}

bool freeTrails(struct Trails *trails) {
  for (int i = 0; i < MAX_TRAILS; i++) {
    free(trails->points[i]);
    trails->points[i] = NULL;
  }
  free(trails->x);
  trails->x = NULL;
  free(trails->y);
  trails->y = NULL;
  free(trails->cosines);
  trails->cosines = NULL;
  free(trails->sines);
  trails->sines = NULL;

  return true;
}

void resetTrails(struct Trails *trails) {
  trails->summed = 0;
  memset(trails->x, 0, TRAIL_POINTS * sizeof(double));
  memset(trails->y, 0, TRAIL_POINTS * sizeof(double));
}

// synthesis: adds circle `i` to all the points of x and y, or takes it away
// when `sign` is -1
static void addCircle(const struct Trails *trails,
                      const struct Cycloid *cycloid, int i, int sign, double *x,
                      double *y) {
  double real = sign * cycloid->radius[i] * cos(cycloid->startThetas[i]);
  double imaginary = sign * cycloid->radius[i] * sin(cycloid->startThetas[i]);

  unsigned int step = (unsigned int)cycloid->omegas[i];
  unsigned int angle = 0;
  for (int m = 0; m < TRAIL_POINTS; m++) {
    // works for negative omegas too, because TRAIL_POINTS is a power of 2
    unsigned int a = angle & (TRAIL_POINTS - 1);
    x[m] += real * trails->cosines[a] - imaginary * trails->sines[a];
    y[m] += real * trails->sines[a] + imaginary * trails->cosines[a];
    angle += step;
  }
}

void updateTrails(struct Trails *trails, const struct Cycloid *cycloid,
                  int count) {
  // the first cycloid does not move, so it leaves no trail
  if (count > cycloid->numCycles - 1)
    count = cycloid->numCycles - 1;
  if (count < 0)
    count = 0;
  trails->count = count;

  // everything before the first trail
  int before = cycloid->numCycles - count;
  for (; trails->summed < before; trails->summed++)
    addCircle(trails, cycloid, trails->summed, 1, trails->x, trails->y);
  for (; trails->summed > before; trails->summed--)
    addCircle(trails, cycloid, trails->summed - 1, -1, trails->x, trails->y);

  // then one more cycloid for each trail
  static double x[TRAIL_POINTS], y[TRAIL_POINTS];
  memcpy(x, trails->x, sizeof(x));
  memcpy(y, trails->y, sizeof(y));
  for (int trail = count - 1; trail >= 0; trail--) {
    addCircle(trails, cycloid, cycloid->numCycles - 1 - trail, 1, x, y);
    for (int m = 0; m < TRAIL_POINTS; m++)
      trails->points[trail][m] = (Vector2){cycloid->center.x + (float)x[m],
                                           cycloid->center.y + (float)y[m]};
  }
}

// the last trail is the brightest, the ones before it fade away
static float trailOpacity(int trail, int count) {
  if (trail == 0)
    return 1.0f;
  float age = (float)trail / (float)count; // from 0 to 1
  return 0.42f * powf(1.0f - age, 1.5f) + 0.05f;
}

// Adds the part of a trail between point `m` and the one after `step` more,
// without the end of it. `until` is how much of the part to add, from 0 to 1.
//
// Straight lines in between the points would show, so when they are far apart
// on screen there is a curve through them.
static void addTrailPart(const Vector2 *points, int m, int step, float until,
                         Camera2D camera) {
  const int mask = TRAIL_POINTS - 1;
  Vector2 start = toScreen(points[m & mask], camera);
  addLinePoint(start);

  Vector2 end = toScreen(points[(m + step) & mask], camera);
  float distance = Vector2Distance(start, end);
  if (distance < 8.0f || isOffScreen(start, end, distance))
    return;

  Vector2 before = toScreen(points[(m - step) & mask], camera);
  Vector2 after = toScreen(points[(m + 2 * step) & mask], camera);
  int pieces = (int)fminf(ceilf(distance / 5.0f), 48.0f);
  for (int i = 1; i < pieces && (float)i / (float)pieces < until; i++)
    addLinePoint(GetSplinePointCatmullRom(before, start, end, after,
                                          (float)i / (float)pieces));
}

// Not all of the points are needed when the cycloids are slow. About 32 for
// each turn of the fastest one is enough for a curve that looks exact
static int trailStep(int numCycles) {
  int step = 1;
  while (TRAIL_POINTS / (2 * step) >= 32 * (numCycles / 2 + 1))
    step *= 2;
  return step;
}

void drawTrails(const struct Trails *trails, const struct Cycloid *cycloid,
                double traced, Camera2D camera, float width) {
  bool whole = traced >= 1.0;
  int step = trailStep(cycloid->numCycles);

  // the first point after the trail began, and how many until now
  int first = 0, points = TRAIL_POINTS / step;
  double now = cycloid->time * TRAIL_POINTS / step;
  if (!whole) {
    first = (int)ceil(now - traced * TRAIL_POINTS / step);
    points = (int)floor(now) - first + 1;
  }

  // faint ones first, so that the last trail is on top
  for (int trail = trails->count - 1; trail >= 0; trail--) {
    float opacity = trailOpacity(trail, trails->count);
    float trail_width = (trail == 0) ? width : 0.6f * width;

    beginLine(whole, trail_width, Fade(WHITE, opacity));
    for (int n = 0; n < points; n++) {
      bool latest = !whole && n == points - 1;
      addTrailPart(trails->points[trail], (first + n) * step, step,
                   latest ? (float)(now - floor(now)) : 1.0f, camera);
    }
    if (!whole) {
      // up to exactly where the cycloid is
      Vector2 end = cycloid->outerPoints[cycloid->numCycles - 1 - trail];
      addLinePoint(toScreen(end, camera));
    }
    endLine();
  }
}
