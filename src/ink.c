// ink.c
// Note: What the ends of the cycloids have drawn so far, when tracing live.
// After the number of cycloids changes, the old trails stay where they are,
// until the cycloids come around again. There they quickly fade, with the new
// ones drawn over them.

#include "../include/ink.h"

#include "raymath.h"

#include "../include/lines.h"
#include "../include/view.h"

#include "math.h"
#include "stdlib.h"
#include "string.h"

#define MASK (TRAIL_POINTS - 1) // goes around the loop, for negative ones too
#define SHRINK_SECONDS 0.15
// parts drawn with different numbers of cycloids are joined when they are this
// close. Otherwise the trail is all dashes while the number keeps changing
#define JOIN_DISTANCE 12.0f

static struct InkLayer createLayer() {
  struct InkLayer layer;
  layer.cycloids = calloc(TRAIL_POINTS, sizeof(int));
  for (int i = 0; i < MAX_TRAILS; i++)
    layer.points[i] = calloc(TRAIL_POINTS, sizeof(Vector2));
  return layer;
}

static void freeLayer(struct InkLayer *layer) {
  free(layer->cycloids);
  layer->cycloids = NULL;
  for (int i = 0; i < MAX_TRAILS; i++) {
    free(layer->points[i]);
    layer->points[i] = NULL;
  }
}

struct Ink createInk() {
  struct Ink ink = {.top = createLayer(), .under = createLayer()};
  clearInk(&ink, 0);
  return ink;
}

bool freeInk(struct Ink *ink) {
  freeLayer(&ink->top);
  freeLayer(&ink->under);
  return true;
}

void clearInk(struct Ink *ink, double time) {
  memset(ink->top.cycloids, 0, TRAIL_POINTS * sizeof(int));
  memset(ink->under.cycloids, 0, TRAIL_POINTS * sizeof(int));
  ink->latest = ((int)ceil(time * TRAIL_POINTS) - 1) & MASK;
  ink->same = 0;
  ink->fadeLength = 0;
}

static void drawPoint(struct Ink *ink, const struct Trails *trails, int m) {
  struct InkLayer *top = &ink->top, *under = &ink->under;

  if (top->cycloids[m] == trails->cycloids) {
    under->cycloids[m] = 0; // the same thing again, so nothing has to fade
  } else {
    under->cycloids[m] = top->cycloids[m];
    top->cycloids[m] = trails->cycloids;
    for (int i = 0; i < MAX_TRAILS; i++) {
      under->points[i][m] = top->points[i][m];
      top->points[i][m] = trails->points[i][m];
    }
  }

  if (top->cycloids[(m - 1) & MASK] != trails->cycloids)
    ink->same = 0;
  if (ink->same < 4 * TRAIL_POINTS) // more would not change anything
    ink->same += 1;
}

void updateInk(struct Ink *ink, const struct Trails *trails,
               const struct Cycloid *cycloid, double wantedFade,
               double deltaTime) {
  int now = (int)floor(cycloid->time * TRAIL_POINTS) & MASK;
  int passed = (now - ink->latest) & MASK;
  for (int i = 1; i <= passed; i++)
    drawPoint(ink, trails, (ink->latest + i) & MASK);
  ink->latest = now;

  // When it gets longer, like after zooming out, the far end only waits. If it
  // went back, trails that are gone would show up again
  wantedFade = fmin(wantedFade, 0.5 * TRAIL_POINTS);
  if (wantedFade > ink->fadeLength)
    ink->fadeLength = fmin(wantedFade, ink->fadeLength + passed);
  else
    ink->fadeLength +=
        (wantedFade - ink->fadeLength) * (1 - exp(-deltaTime / SHRINK_SECONDS));
}

static bool isWhole(const struct Ink *ink, const struct Trails *trails) {
  // the number can have changed, with nothing drawn yet since
  return ink->same > TRAIL_POINTS &&
         ink->top.cycloids[ink->latest] == trails->cycloids;
}

bool isInkDone(const struct Ink *ink, const struct Trails *trails) {
  return isWhole(ink, trails) &&
         ink->same > TRAIL_POINTS + ink->fadeLength + 1;
}

// ---------------------------------------------------------------------------
// Draw
//
// From here on, points are counted from the latest one. Ahead of it, from 1 to
// TRAIL_POINTS, is `top`. That is a whole loop, the oldest first, and ends with
// the latest point again. Behind it, from 0 to -fadeLength, is `under`, which
// joins the part of `top` that was drawn together with it.
// ---------------------------------------------------------------------------

static const struct InkLayer *layerAt(const struct Ink *ink, int n) {
  return n > 0 ? &ink->top : &ink->under;
}

static int cycloidsAt(const struct Ink *ink, int n) {
  return layerAt(ink, n)->cycloids[(ink->latest + n) & MASK];
}

// points in a row that were drawn with the same number of cycloids
struct Run {
  const struct Ink *ink;
  const Vector2 *whole; // the whole path, only known for the present number
  int trail;
  int from, to;
};

static bool isKnown(const struct Run *run, int n) {
  return run->whole != NULL || (n >= run->from && n <= run->to);
}

static Vector2 runPoint(const struct Run *run, int n, Camera2D camera) {
  int m = (run->ink->latest + n) & MASK;
  const Vector2 *points =
      run->whole ? run->whole : layerAt(run->ink, n)->points[run->trail];
  return toScreen(points[m], camera);
}

static void addRunPart(const struct Run *run, int n, int next, float until,
                       Camera2D camera) {
  int length = next - n;
  Vector2 start = runPoint(run, n, camera);
  Vector2 end = runPoint(run, next, camera);

  // where the run ends, go on straight
  Vector2 before = isKnown(run, n - length)
                       ? runPoint(run, n - length, camera)
                       : Vector2Subtract(Vector2Scale(start, 2), end);
  Vector2 after = isKnown(run, next + length)
                      ? runPoint(run, next + length, camera)
                      : Vector2Subtract(Vector2Scale(end, 2), start);
  addTrailCurve(before, start, end, after, until);
}

static float strengthAt(const struct Ink *ink, int n) {
  if (n > 0)
    return 1.0f;
  return Clamp(1.0f + (float)(n / fmax(ink->fadeLength, 1e-6)), 0, 1);
}

// goes on to the first point of the next run, when it is close
static void joinNextRun(const struct Run *run, int count, Camera2D camera) {
  int next = run->to + 1, m = (run->ink->latest + next) & MASK;
  if (next > TRAIL_POINTS ||
      run->trail >= trailCount(cycloidsAt(run->ink, next), count))
    return;

  Vector2 there = toScreen(layerAt(run->ink, next)->points[run->trail][m],
                           camera);
  float distance = Vector2Distance(runPoint(run, run->to, camera), there);
  if (distance < JOIN_DISTANCE * camera.zoom)
    addLinePoint(there);
}

static void drawRun(const struct Run *run, int cycloids, int count,
                    const struct Cycloid *cycloid, float width, Color color,
                    Camera2D camera) {
  const struct Ink *ink = run->ink;
  int step = trailStep(cycloids);

  beginLine(false, width, color);
  for (int n = run->from; n < run->to;) {
    // always the same points of the path, or it would shimmer
    int next = n + step - ((ink->latest + n) & (step - 1));
    // the fading has to look smooth, however few points the path needs
    if (n <= 0 && next > n + 8)
      next = n + 8;
    if (next > run->to)
      next = run->to;
    setLineOpacity(strengthAt(ink, n));
    addRunPart(run, n, next, 1.0f, camera);
    n = next;
  }

  setLineOpacity(strengthAt(ink, run->to));
  if (run->to == TRAIL_POINTS && run->whole) {
    // up to exactly where the cycloid is
    double now = cycloid->time * TRAIL_POINTS;
    addRunPart(run, run->to, run->to + 1, (float)(now - floor(now)), camera);
    Vector2 pen = cycloid->outerPoints[cycloid->numCycles - 1 - run->trail];
    addLinePoint(toScreen(pen, camera));
  } else {
    addLinePoint(runPoint(run, run->to, camera));
    joinNextRun(run, count, camera);
  }
  endLine();
}

void drawInk(const struct Ink *ink, const struct Trails *trails,
             const struct Cycloid *cycloid, int count, Camera2D camera,
             float width) {
  // when all of it is the same there is no need to look for runs, only at what
  // is still fading
  bool whole = isWhole(ink, trails);
  int first = -(int)floor(ink->fadeLength);
  int last = whole ? 0 : TRAIL_POINTS;

  // faint ones first, so that the last trail is on top
  for (int trail = count - 1; trail >= 0; trail--) {
    if (whole)
      drawTrail(trails, trail, count, camera, width);

    for (int from = first; from <= last;) {
      int cycloids = cycloidsAt(ink, from);
      int to = from;
      while (to < last && cycloidsAt(ink, to + 1) == cycloids)
        to++;

      int trails_here = trailCount(cycloids, count);
      if (trail < trails_here) {
        struct Run run = {.ink = ink, .trail = trail, .from = from, .to = to};
        if (cycloids == trails->cycloids)
          run.whole = trails->points[trail];
        drawRun(&run, cycloids, count, cycloid, trailWidth(trail, width),
                Fade(WHITE, trailOpacity(trail, trails_here)), camera);
      }
      from = to + 1;
    }
  }
}
