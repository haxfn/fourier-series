// fourier.c
// author: vishalpaudel
// 2024-04-06
// Note: For sampling a given `Sketch` (an array of `Vector2` vertices) as a
// continuous function, and finding its fourier coefficients

#include "../include/fourier.h"

#include "raymath.h"

#include "math.h"
#include "stdlib.h"

#define TIME_POINTS 10000

// a_k = integral of x(t) * e^(-j * k * 2 * pi * t) dt, for t from 0 to 1
//
// The sketch is sampled once, and all the terms share the samples. Every angle
// needed is a multiple of (2 * pi / TIME_POINTS), so sin and cos are looked up.
bool updateFourier(struct Cycloid *cycloid, const struct Sketch *sketch) {
  if (sketch->index < 0)
    return false;

  Vector2 *samples = malloc(TIME_POINTS * sizeof(Vector2));
  double *cosines = malloc(TIME_POINTS * sizeof(double));
  double *sines = malloc(TIME_POINTS * sizeof(double));

  for (int m = 0; m < TIME_POINTS; m++) {
    samples[m] = sampleSketch(sketch, (double)m / TIME_POINTS);
    cosines[m] = cos(2 * PI * m / TIME_POINTS);
    sines[m] = sin(2 * PI * m / TIME_POINTS);
  }

  for (int i = 0; i < MAX_CYCLOIDS; i++) {
    // the angle goes backwards by k steps for each sample
    int step = (TIME_POINTS - cycloid->omegas[i] % TIME_POINTS) % TIME_POINTS;
    int angle = 0;

    double real = 0, imaginary = 0;
    for (int m = 0; m < TIME_POINTS; m++) {
      real += samples[m].x * cosines[angle] - samples[m].y * sines[angle];
      imaginary += samples[m].x * sines[angle] + samples[m].y * cosines[angle];

      angle += step;
      if (angle >= TIME_POINTS)
        angle -= TIME_POINTS;
    }
    real /= TIME_POINTS;
    imaginary /= TIME_POINTS;

    cycloid->radius[i] = sqrt(real * real + imaginary * imaginary);
    cycloid->startThetas[i] = atan2(imaginary, real);
  }

  free(samples);
  free(cosines);
  free(sines);
  return true;
}

Vector2 sampleSketch(const struct Sketch *sketch, double t) {
  // takes the index of the sketch to be a predictor of the time index
  // assumption, sampling of mouse location in the code will be in line with
  // uniform time
  int count = sketch->index + 1;
  double real_index = t * count;
  int floor_index = (int)floor(real_index);
  double fraction = real_index - floor_index;

  // the sketch is a loop, after the last vertex comes the first
  Vector2 floor_point = sketch->vertices[floor_index % count];
  Vector2 ceil_point = sketch->vertices[(floor_index + 1) % count];

  return Vector2Lerp(floor_point, ceil_point, (float)fraction);
}
