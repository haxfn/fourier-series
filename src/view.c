// view.c
// Note: The camera. Zooming in follows the end of the last cycloid.

#include "../include/view.h"

#include "../include/constants.h"

#include "math.h"

#define ZOOM_SECONDS 0.45 // to cover about two thirds of a zoom
#define FIT 0.84f         // how much of the area the drawing takes up

struct View createView(Vector2 size) {
  struct View view = {.size = size, .zoomed = false, .zoom = 1.0f};
  view.camera.zoom = 1.0f;
  return view;
}

void resetZoom(struct View *view) {
  view->zoomed = false;
  view->zoom = 1.0f;
}

void updateView(struct View *view, Vector2 pen, Rectangle area,
                double deltaTime) {
  // zoom by the same factor in the same time, whatever the frame rate is
  double goal = view->zoomed ? log(ZOOM_AFTER_ZOOM) : 0.0;
  double now = log(view->zoom);
  now += (goal - now) * (1.0 - exp(-deltaTime / ZOOM_SECONDS));
  if (fabs(goal - now) < 0.001)
    now = goal;
  view->zoom = (float)exp(now);

  float fit = FIT * fminf(area.width / view->size.x, area.height / view->size.y);
  view->camera.zoom = fit * view->zoom;

  // Where the pen should be on screen, away from the middle. All of the way
  // when not zoomed, so the drawing stays in place, and none when zoomed in.
  // Following the pen itself, and not chasing it, keeps it from running away.
  float away = fit * (ZOOM_AFTER_ZOOM - view->zoom) / (ZOOM_AFTER_ZOOM - 1.0f);

  view->camera.target = pen;
  view->camera.offset =
      (Vector2){area.x + 0.5f * area.width + away * pen.x,
                area.y + 0.5f * area.height + away * pen.y};
}

double viewSlowdown(const struct View *view) {
  return pow(ZOOM_SLOWDOWN, log(view->zoom) / log(ZOOM_AFTER_ZOOM));
}
