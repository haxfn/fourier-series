// fourier.h
// author: vishalpaudel
// 2024-04-06
// Note: For sampling a given `Sketch` (an array of `Vector2` vertices) as a
// continuous function, and finding its fourier coefficients

#ifndef FOURIER_SERIES_FOURIER_H
#define FOURIER_SERIES_FOURIER_H

#include "cycloid.h"
#include "sketch.h"

// analysis: finds the radius and starting angle of every cycloid
bool updateFourier(struct Cycloid *cycloid, const struct Sketch *sketch);

// the sketch as a function of time, t goes from 0 to 1
Vector2 sampleSketch(const struct Sketch *sketch, double t);

#endif // FOURIER_SERIES_FOURIER_H
