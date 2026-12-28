// constants.h
// author: vishalpaudel

#ifndef FOURIER_SERIES_CONSTANTS_H
#define FOURIER_SERIES_CONSTANTS_H

// The first drawing on screen, an index into DRAWING_NAMES in main.c
#define DEFAULT_DRAWING 0

#define MAX_FPS 60

// Only for the experiments in test/, the colors of the app are in main.c
#define CIRCUMFERENCE_COLOR LIGHTGRAY
#define BACKGROUND_COLOR BLACK
#define PEN_COLOR RAYWHITE
#define TEXT_COLOR LIGHTGRAY

// Drawings are read from file into a box of this size, centered on (0, 0)
#define SCREEN_HEIGHT 1000
#define SCREEN_WIDTH 1500

// Cycloids are the rotating circles, one for each term of the series
#define MAX_CYCLOIDS 500
#define DEFAULT_CYCLOIDS 50

// Trails follow the end of the last cycloid, the 2nd last, the 3rd last, ...
#define MAX_TRAILS 15
#define DEFAULT_TRAILS 15

// Points on each trail. Has to be a power of 2, and more than twice the highest
// frequency (MAX_CYCLOIDS / 2)
#define TRAIL_POINTS 8192

// Seconds for an old trail to fade, once the cycloids draw a new one there
#define FADE_SECONDS 0.5

// Seconds for the first cycloid to go around once
#define NORMAL_TIME_PERIOD 30.0
// Zoomed in, everything is this many times slower
#define ZOOM_SLOWDOWN 8.0
#define ZOOM_AFTER_ZOOM 25.0f

#define MAX_VERTICES 8000
#define DELTA_VERTICES 0.0

#endif // FOURIER_SERIES_CONSTANTS_H
