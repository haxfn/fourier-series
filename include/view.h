// view.h
// Note: The camera. Zooming in follows the end of the last cycloid.

#ifndef FOURIER_SERIES_VIEW_H
#define FOURIER_SERIES_VIEW_H

#include "raylib.h"

struct View {
  Vector2 size; // size of the part of the world to fit in the area
  bool zoomed;  // where the zoom is going, in or out
  float zoom;   // where it is now, from 1 to ZOOM_AFTER_ZOOM

  Camera2D camera;
};

struct View createView(Vector2 size);

// `pen` is the end of the last cycloid, and `area` is the part of the window
// that is free to draw in
void updateView(struct View *view, Vector2 pen, Rectangle area,
                double deltaTime);

// back to where nothing is zoomed, at once
void resetZoom(struct View *view);

// GetWorldToScreen2D without rotation, and without making a matrix for every
// point
static inline Vector2 toScreen(Vector2 point, Camera2D camera) {
  return (Vector2){(point.x - camera.target.x) * camera.zoom + camera.offset.x,
                   (point.y - camera.target.y) * camera.zoom + camera.offset.y};
}

// how much slower the time should go at this zoom, from 1 to ZOOM_SLOWDOWN
double viewSlowdown(const struct View *view);

#endif // FOURIER_SERIES_VIEW_H
