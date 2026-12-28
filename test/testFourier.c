// testFourier.c
// Note: Checks the maths, without opening a window. See test/run.sh

#include "../include/constants.h"
#include "../include/cycloid.h"
#include "../include/fourier.h"
#include "../include/readPoints.h"
#include "../include/trails.h"
#include "../include/view.h"

#include "raymath.h"

#include <math.h>
#include <stdio.h>

static int failures = 0;

static void check(bool passed, const char *what, double value) {
  printf("%s  %s (%g)\n", passed ? "ok  " : "FAIL", what, value);
  if (!passed)
    failures += 1;
}

static struct Sketch circle(float radius, int corners) {
  struct Sketch sketch = createSketch();
  for (int i = 0; i < corners; i++) {
    float angle = 2 * PI * (float)i / (float)corners;
    updateSketch(&sketch,
                 (Vector2){radius * cosf(angle), radius * sinf(angle)});
  }
  return sketch;
}

// average distance between the sketch and the trail of the last cycloid
static double errorWith(int cycloids, struct Cycloid *cycloid,
                        struct Trails *trails, const struct Sketch *sketch) {
  cycloid->numCycles = cycloids;
  updateTrails(trails, cycloid, 1);
  double sum = 0;
  for (int m = 0; m < TRAIL_POINTS; m++)
    sum += Vector2Distance(trails->points[0][m],
                           sampleSketch(sketch, (double)m / TRAIL_POINTS));
  return sum / TRAIL_POINTS;
}

static void testCircle(void) {
  struct Cycloid cycloid = createCycloid(MAX_CYCLOIDS, (Vector2){0, 0});
  struct Sketch sketch = circle(200, 4000);
  updateFourier(&cycloid, &sketch);

  double others = 0;
  for (int i = 0; i < MAX_CYCLOIDS; i++)
    if (cycloid.omegas[i] != 1)
      others = fmax(others, cycloid.radius[i]);
  check(fabs(cycloid.radius[1] - 200) < 0.01, "a circle has one cycloid",
        cycloid.radius[1]);
  check(others < 0.01, "a circle has no other cycloids", others);

  freeSketch(&sketch);
  freeCycloid(&cycloid);
}

static void testDrawing(const char *name) {
  printf("%s\n", name);
  struct Cycloid cycloid = createCycloid(MAX_CYCLOIDS, (Vector2){0, 0});
  struct Trails trails = createTrails();
  struct Sketch sketch =
      readPointsFile(TextFormat("assets/points-svg/%s.txt", name));
  updateFourier(&cycloid, &sketch);

  resetTrails(&trails);
  double few = errorWith(10, &cycloid, &trails, &sketch);
  double some = errorWith(51, &cycloid, &trails, &sketch);
  double all = errorWith(MAX_CYCLOIDS, &cycloid, &trails, &sketch);
  check(few > some && some > all, "more cycloids are closer to the drawing",
        some / few);
  printf("      average distance with all cycloids is %.2f pixels\n", all);

  // Parseval: what is left of the drawing is exactly what the cycloids do not
  // have, no more and no less. Compared to all of the drawing, because both are
  // small differences of large numbers
  double left = 0, total = 0, cycloids = 0;
  for (int m = 0; m < TRAIL_POINTS; m++) {
    Vector2 point = sampleSketch(&sketch, (double)m / TRAIL_POINTS);
    left += Vector2DistanceSqr(trails.points[0][m], point) / TRAIL_POINTS;
    total += Vector2LengthSqr(point) / TRAIL_POINTS;
  }
  for (int i = 0; i < MAX_CYCLOIDS; i++)
    cycloids += cycloid.radius[i] * cycloid.radius[i];
  printf("      squares: %.4f left, %.4f expected, %.0f in all\n", left,
         total - cycloids, total);
  check(fabs(left - (total - cycloids)) < 1e-5 * total,
        "what is left is what it should be", (left - total + cycloids) / total);

  // the cycloids have to be on the trails, whenever and however many there are
  double apart = 0;
  const int counts[] = {1, 2, 9, 50, 500};
  for (int c = 0; c < 5; c++) {
    cycloid.numCycles = counts[c];
    updateTrails(&trails, &cycloid, MAX_TRAILS);
    for (int m = 0; m < TRAIL_POINTS; m += 97) {
      cycloid.time = 0;
      updateCycloid(&cycloid, (double)m / TRAIL_POINTS);
      for (int trail = 0; trail < trails.count; trail++)
        apart = fmax(
            apart, Vector2Distance(trails.points[trail][m],
                                   cycloid.outerPoints[counts[c] - 1 - trail]));
    }
  }
  check(apart < 0.01, "cycloids are on their trails, in pixels", apart);

  freeSketch(&sketch);
  freeTrails(&trails);
  freeCycloid(&cycloid);
}

// zooms in, stays, and zooms out, while the pen keeps moving
static void testZoom(double framesPerSecond, Vector2 window) {
  struct Cycloid cycloid = createCycloid(MAX_CYCLOIDS, (Vector2){0, 0});
  struct Sketch sketch = readPointsFile("assets/points-svg/peanocurve.txt");
  updateFourier(&cycloid, &sketch);

  double in = 0, out = 0, settled = 0;
  for (double start = 0.05; start < 1; start += 0.1) {
    struct View view = createView(sketchSize(&sketch));
    cycloid.time = start;
    for (int frame = 0; frame < 14 * framesPerSecond; frame++) {
      double seconds = frame / framesPerSecond;
      view.zoomed = seconds > 1 && seconds < 8;
      updateCycloid(&cycloid, 1 / framesPerSecond / NORMAL_TIME_PERIOD /
                                  viewSlowdown(&view));
      Vector2 pen = cycloid.outerPoints[cycloid.numCycles - 1];
      updateView(&view, pen, (Rectangle){0, 0, window.x, window.y},
                 1 / framesPerSecond);

      Vector2 on_screen = GetWorldToScreen2D(pen, view.camera);
      double x = fabs(on_screen.x - window.x / 2) / (window.x / 2);
      double y = fabs(on_screen.y - window.y / 2) / (window.y / 2);
      if (view.zoomed)
        in = fmax(in, fmax(x, y));
      else
        out = fmax(out, fmax(x, y));
      if (seconds > 7 && view.zoomed)
        settled = fmax(settled, hypot(x * window.x / 2, y * window.y / 2));
    }
    check(view.zoom == 1.0f, "zooms all the way back out", view.zoom);
  }
  check(in < 1, "pen stays on screen while zooming in", in);
  check(out < 1, "pen stays on screen while zooming out", out);
  check(settled < 3, "pen ends up in the middle, in pixels", settled);

  freeSketch(&sketch);
  freeCycloid(&cycloid);
}

int main(void) {
  testCircle();

  const char *names[] = {"peanocurve", "inf",     "music",
                         "fourier",    "plaksha", "twitter"};
  for (int i = 0; i < 6; i++)
    testDrawing(names[i]);

  printf("zoom at 60 frames a second\n");
  testZoom(60, (Vector2){1500, 1000});
  printf("zoom at 20 frames a second, on a phone\n");
  testZoom(20, (Vector2){390, 844});

  printf("%d failed\n", failures);
  return failures > 0;
}
