// ink.h
// Note: What the ends of the cycloids have drawn so far, when tracing live.
// After the number of cycloids changes, the old trails stay where they are,
// until the cycloids come around again. There they quickly fade, with the new
// ones drawn over them.

#ifndef FOURIER_SERIES_INK_H
#define FOURIER_SERIES_INK_H

#include "cycloid.h"
#include "raylib.h"
#include "trails.h"

struct InkLayer {
  // how many cycloids there were when each point was drawn, 0 if it is empty.
  // Has the same points as the trails do
  int *cycloids;
  Vector2 *points[MAX_TRAILS];
};

struct Ink {
  struct InkLayer top;
  struct InkLayer under; // what was there before the cycloids last came by

  int latest; // the last point drawn
  int same;   // points in a row drawn with the same number of cycloids

  // `under` is as strong as ever at the latest point, and gone this many points
  // behind it
  double fadeLength;
};

struct Ink createInk();

bool freeInk(struct Ink *ink);

// nothing is drawn any more, and drawing starts from this time of the cycloids
void clearInk(struct Ink *ink, double time);

// Draws up to where the cycloids are now. `wantedFade` is how many points the
// old trails should take to fade
void updateInk(struct Ink *ink, const struct Trails *trails,
               const struct Cycloid *cycloid, double wantedFade,
               double deltaTime);

// all of the trail is there, and it will look the same from now on
bool isInkDone(const struct Ink *ink, const struct Trails *trails);

// draws `count` trails, or fewer where there were not as many cycloids
void drawInk(const struct Ink *ink, const struct Trails *trails,
             const struct Cycloid *cycloid, int count, Camera2D camera,
             float width);

#endif // FOURIER_SERIES_INK_H
