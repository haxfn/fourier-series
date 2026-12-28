// testFourier.c
// Note: Checks the maths, without opening a window. See test/run.sh

#include "../include/constants.h"
#include "../include/cycloid.h"
#include "../include/fourier.h"
#include "../include/ink.h"
#include "../include/readPoints.h"
#include "../include/trails.h"
#include "../include/view.h"

#include "raymath.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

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

// lets the cycloids draw for a while, `speed` is in turns of the first cycloid
static void trace(double turns, double speed, struct Ink *ink,
                  struct Trails *trails, struct Cycloid *cycloid) {
  int frames = (int)round(turns / speed * 60);
  for (int i = 0; i < frames; i++) {
    updateCycloid(cycloid, speed / 60);
    updateTrails(trails, cycloid, MAX_TRAILS);
    updateInk(ink, trails, cycloid, FADE_SECONDS * speed * TRAIL_POINTS,
              1 / 60.0);
  }
}

// Goes back from the latest point, and counts how many in a row were drawn with
// this many cycloids. They also have to be where these cycloids go
static int countInk(const struct InkLayer *layer, int latest, int cycloids,
                    struct Cycloid *cycloid) {
  static struct Trails right;
  if (right.x == NULL)
    right = createTrails();
  struct Cycloid copy = *cycloid;
  copy.numCycles = cycloids;
  resetTrails(&right);
  updateTrails(&right, &copy, MAX_TRAILS);

  int count = 0;
  for (; count < TRAIL_POINTS; count++) {
    int m = (latest - count) & (TRAIL_POINTS - 1);
    if (layer->cycloids[m] != cycloids)
      break;
    for (int trail = 0; trail < right.count; trail++)
      if (Vector2Distance(layer->points[trail][m], right.points[trail][m]) >
          0.01f)
        return -1;
  }
  return count;
}

// changes the number of cycloids while they are drawing
static void testInk(void) {
  struct Cycloid cycloid = createCycloid(50, (Vector2){0, 0});
  struct Sketch sketch = readPointsFile("assets/points-svg/peanocurve.txt");
  updateFourier(&cycloid, &sketch);
  struct Trails trails = createTrails();
  struct Ink ink = createInk();
  const double speed = 1 / NORMAL_TIME_PERIOD;
  const int all = TRAIL_POINTS;

  trace(0.25, speed, &ink, &trails, &cycloid);
  int drawn = countInk(&ink.top, ink.latest, 50, &cycloid);
  check(drawn == ink.latest + 1 && abs(drawn - all / 4) < 8,
        "a quarter of a turn draws a quarter", drawn);
  trace(1, speed, &ink, &trails, &cycloid);
  check(countInk(&ink.top, ink.latest, 50, &cycloid) == all &&
            isInkDone(&ink, &trails),
        "a whole turn draws all of it", ink.same);

  // nothing happens while the time stands still
  cycloid.numCycles = 200;
  updateCycloid(&cycloid, 0);
  updateTrails(&trails, &cycloid, MAX_TRAILS);
  updateInk(&ink, &trails, &cycloid, 0, 1 / 60.0);
  check(countInk(&ink.top, ink.latest, 50, &cycloid) == all &&
            !isInkDone(&ink, &trails),
        "a new number of cycloids leaves the old trails", all);

  trace(0.1, speed, &ink, &trails, &cycloid);
  drawn = countInk(&ink.top, ink.latest, 200, &cycloid);
  int old = countInk(&ink.top, ink.latest - drawn, 50, &cycloid);
  check(abs(drawn - all / 10) < 8, "new trails behind the cycloids", drawn);
  check(old == all - drawn, "old trails ahead of the cycloids", old);
  int fading = countInk(&ink.under, ink.latest, 50, &cycloid);
  double seconds = ink.fadeLength / speed / all;
  check(fading >= ink.fadeLength && fabs(seconds - FADE_SECONDS) < 0.03,
        "old trails fade for half a second", seconds);

  // every frame another number, like when the slider is dragged
  bool kept = true;
  for (int number = 201; number <= 230; number++) {
    cycloid.numCycles = number;
    trace(speed / 60, speed, &ink, &trails, &cycloid);
    kept = kept && countInk(&ink.top, ink.latest, number, &cycloid) >= 4;
  }
  check(kept, "each number draws its own part", 30);

  // slower after zooming in, and fast again: what is gone stays gone
  double end = -1e9, back = 0, before = 0;
  for (int i = 0; i < 600; i++) {
    double now = (i / 100 % 2) ? speed : speed / ZOOM_SLOWDOWN;
    int latest = ink.latest;
    trace(now / 60, now, &ink, &trails, &cycloid);
    before += (ink.latest - latest) & (all - 1);
    back = fmax(back, end - (before - ink.fadeLength));
    end = before - ink.fadeLength;
  }
  check(back < 1e-6, "trails that are gone do not come back", back);

  trace(1.1, speed, &ink, &trails, &cycloid);
  check(countInk(&ink.top, ink.latest, 230, &cycloid) == all &&
            isInkDone(&ink, &trails),
        "after another turn all of it is new", ink.same);

  freeInk(&ink);
  freeTrails(&trails);
  freeSketch(&sketch);
  freeCycloid(&cycloid);
}

int main(void) {
  testCircle();

  printf("changing the number of cycloids\n");
  testInk();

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
