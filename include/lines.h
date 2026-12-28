// lines.h
// Note: Smooth lines of any width, in screen coordinates. The lines that come
// with OpenGL are only 1 pixel wide on the web, and jagged in render textures.

#ifndef FOURIER_SERIES_LINES_H
#define FOURIER_SERIES_LINES_H

#include "raylib.h"

void loadLines();

void unloadLines();

// lines can only be drawn in between these two
void beginLineMode();

void endLineMode();

// one line: begin it, add its points in order, end it
void beginLine(bool closed, float width, Color color);

void addLinePoint(Vector2 point);

// for the points added after it, from 0 to 1. Lines begin with 1
void setLineOpacity(float opacity);

void endLine();

void drawCircleLine(Vector2 center, float radius, float width, Color color);

// nothing of a line from `a` to `b` is in the window, not even within `margin`
bool isOffScreen(Vector2 a, Vector2 b, float margin);

// Draws over what is there, and keeps the canvas opaque. Otherwise the web page
// would shine through wherever something faint was drawn
void beginOpaqueBlend(bool additive);

void endOpaqueBlend();

#endif // FOURIER_SERIES_LINES_H
