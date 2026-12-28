// main.c
// author: vishalpaudel
// Note: Brings everything together, and draws out the fourier series expansion
// of a sketch

#include "include/bloom.h"
#include "include/constants.h"
#include "include/cycloid.h"
#include "include/fourier.h"
#include "include/ink.h"
#include "include/lines.h"
#include "include/readPoints.h"
#include "include/sketch.h"
#include "include/trails.h"
#include "include/view.h"

#include "raylib.h"
#include "raymath.h"

#include "math.h"

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#define FROM_PAGE EMSCRIPTEN_KEEPALIVE // web/minshell.html calls these
#else
#define FROM_PAGE
#endif

// web/minshell.html has the same list, in the same order
static const char *DRAWING_NAMES[] = {"peanocurve", "inf",     "music",
                                      "fourier",    "plaksha", "twitter"};
#define NUM_DRAWINGS (int)(sizeof(DRAWING_NAMES) / sizeof(DRAWING_NAMES[0]))
#define OWN_DRAWING (-1)
#define NO_DRAWING (-2)

struct Theme {
  Color background;
  Color drawing;
  Color circle;
  Color arm;
  Color trail;
  Color text;
};

static const struct Theme DARK = {.background = {7, 8, 11, 255},
                                  .drawing = {74, 134, 214, 150},
                                  .circle = {206, 212, 224, 78},
                                  .arm = {232, 236, 244, 170},
                                  .trail = {255, 132, 28, 255},
                                  .text = {160, 166, 178, 255}};

static const struct Theme LIGHT = {.background = {255, 255, 255, 255},
                                   .drawing = {44, 104, 186, 130},
                                   .circle = {52, 58, 70, 84},
                                   .arm = {34, 38, 48, 170},
                                   .trail = {226, 92, 4, 255},
                                   .text = {92, 98, 110, 255}};

static struct {
  int cycloids;
  int trails;
  bool instant; // the whole trail at once, or live, as the cycloids draw it
  bool light;
  float glow;
  float speed;
  bool showDrawing;
  bool showCycloids;
} settings = {.cycloids = DEFAULT_CYCLOIDS,
              .trails = DEFAULT_TRAILS,
              .instant = false,
              .light = false,
              .glow = 1.0f,
              .speed = 1.0f,
              .showDrawing = true,
              .showCycloids = true};

static struct {
  struct Cycloid cycloid;
  struct Trails trails;
  struct Ink ink; // the trails as drawn so far, when tracing live
  struct Bloom bloom;
  struct View view;

  struct Sketch sketch;
  struct Sketch draft; // the one being drawn, with the mouse still down
  bool sketching;

  int drawing;
  int wantedDrawing; // loaded at the start of the next frame

  // taken up by buttons and menus, in pixels of the page
  float topMargin, bottomMargin;

  bool trailsChanged; // the trails have to be found again
  bool bloomChanged;  // the trails are fine, but have to be drawn again
} app = {.drawing = NO_DRAWING,
         .wantedDrawing = DEFAULT_DRAWING,
         .trailsChanged = true,
         .bloomChanged = true};

// ---------------------------------------------------------------------------
// The page around the canvas
// ---------------------------------------------------------------------------

#if defined(PLATFORM_WEB)
// lets the menu know about what happened on the canvas
EM_JS(void, tellPage, (int drawing, bool zoomed), {
  if (Module.onAppChange)
    Module.onAppChange(drawing, !!zoomed);
});
#else
static void tellPage(int drawing, bool zoomed) {
  (void)drawing;
  (void)zoomed;
}
#endif

static int clampInt(int value, int low, int high) {
  return value < low ? low : (value > high ? high : value);
}

FROM_PAGE void setCycloids(int count) {
  settings.cycloids = clampInt(count, 1, MAX_CYCLOIDS);
  app.trailsChanged = true;
}

FROM_PAGE void setTrails(int count) {
  settings.trails = clampInt(count, 1, MAX_TRAILS);
  app.bloomChanged = true;
}

FROM_PAGE void setInstant(bool instant) {
  if (settings.instant && !instant)
    clearInk(&app.ink, app.cycloid.time); // start over, from where it is
  settings.instant = instant;
  app.bloomChanged = true;
}

FROM_PAGE void setLight(bool light) { settings.light = light; }

FROM_PAGE void setGlow(float glow) { settings.glow = Clamp(glow, 0, 3); }

FROM_PAGE void setSpeed(float speed) { settings.speed = Clamp(speed, 0, 10); }

FROM_PAGE void setShowDrawing(bool show) { settings.showDrawing = show; }

FROM_PAGE void setShowCycloids(bool show) { settings.showCycloids = show; }

FROM_PAGE void setMargins(float top, float bottom) {
  app.topMargin = top;
  app.bottomMargin = bottom;
  app.bloomChanged = true;
}

FROM_PAGE void setDrawing(int drawing) {
  if (drawing >= 0 && drawing < NUM_DRAWINGS)
    app.wantedDrawing = drawing;
}

FROM_PAGE void setZoomed(bool zoomed) {
  app.view.zoomed = zoomed && app.drawing != NO_DRAWING;
  tellPage(app.drawing, app.view.zoomed);
}

FROM_PAGE void eraseDrawing() {
  app.drawing = NO_DRAWING;
  resetZoom(&app.view);
  tellPage(app.drawing, false);
}

#if defined(PLATFORM_WEB)
FROM_PAGE void setPaused(bool paused) {
  if (paused)
    emscripten_pause_main_loop();
  else
    emscripten_resume_main_loop();
}
#endif

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

static Vector2 windowSize() {
  return (Vector2){(float)GetScreenWidth(), (float)GetScreenHeight()};
}

// screen pixels for each pixel of the page or desktop
static float pixelRatio() {
#if defined(PLATFORM_WEB)
  return Clamp((float)emscripten_get_device_pixel_ratio(), 1, 2);
#else
  return 1.0f;
#endif
}

static Rectangle freeArea() {
  float top = app.topMargin * pixelRatio();
  float bottom = app.bottomMargin * pixelRatio();
  Vector2 window = windowSize();
  return (Rectangle){0, top, window.x, fmaxf(1, window.y - top - bottom)};
}

#if defined(PLATFORM_WEB)
static Vector2 canvasSize() {
  double width = SCREEN_WIDTH, height = SCREEN_HEIGHT;
  emscripten_get_element_css_size("#canvas", &width, &height);
  return (Vector2){fmaxf(1, floorf((float)width * pixelRatio())),
                   fmaxf(1, floorf((float)height * pixelRatio()))};
}
#endif

// starts tracing whatever is in app.sketch now
static void startDrawing(int drawing) {
  app.drawing = drawing;
  updateFourier(&app.cycloid, &app.sketch);
  app.cycloid.time = 0;
  clearInk(&app.ink, 0);
  resetTrails(&app.trails);
  app.trailsChanged = true;
  tellPage(app.drawing, app.view.zoomed);
}

static void loadDrawing(int drawing) {
  freeSketch(&app.sketch);
  app.sketch = readPointsFile(
      TextFormat("assets/points-svg/%s.txt", DRAWING_NAMES[drawing]));
  app.sketch.connectFirstLast = true;
  app.view.size = sketchSize(&app.sketch);
  startDrawing(drawing);
}

static void handleSketching() {
  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    app.sketching = true;
    clearSketch(&app.draft);
    if (app.view.zoom > 1.0f) {
      resetZoom(&app.view);
      updateView(&app.view, Vector2Zero(), freeArea(), 0);
      tellPage(app.drawing, false);
    }
  }
  if (!app.sketching)
    return;

  updateSketch(&app.draft,
               GetScreenToWorld2D(GetMousePosition(), app.view.camera));

  if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
    app.sketching = false;
    app.bloomChanged = true;
    // a click is not a drawing, and leaves the one before as it was
    if (app.draft.index >= 3) {
      struct Sketch old = app.sketch;
      app.sketch = app.draft;
      app.sketch.connectFirstLast = true;
      app.draft = old;
      app.draft.connectFirstLast = false;
      startDrawing(OWN_DRAWING);
    }
  }
}

#if !defined(PLATFORM_WEB)
static bool isKeyRepeating(int key) {
  return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

static void handleKeys() {
  if (isKeyRepeating(KEY_A))
    setCycloids(settings.cycloids + 1);
  if (isKeyRepeating(KEY_D))
    setCycloids(settings.cycloids - 1);
  if (isKeyRepeating(KEY_W))
    setTrails(settings.trails + 1);
  if (isKeyRepeating(KEY_S))
    setTrails(settings.trails - 1);
  if (IsKeyPressed(KEY_SPACE))
    setZoomed(!app.view.zoomed);
  if (IsKeyPressed(KEY_I))
    setInstant(!settings.instant);
  if (IsKeyPressed(KEY_N))
    setDrawing((app.drawing < 0 ? 0 : app.drawing + 1) % NUM_DRAWINGS);
  if (IsKeyPressed(KEY_E))
    eraseDrawing();
  if (IsKeyPressed(KEY_L))
    setLight(!settings.light);
  if (IsKeyPressed(KEY_O))
    setShowDrawing(!settings.showDrawing);
  if (IsKeyPressed(KEY_C))
    setShowCycloids(!settings.showCycloids);
}
#endif

static Vector2 penPosition() {
  return app.cycloid.outerPoints[app.cycloid.numCycles - 1];
}

static void update() {
#if defined(PLATFORM_WEB)
  Vector2 size = canvasSize();
  if (size.x != windowSize().x || size.y != windowSize().y) {
    SetWindowSize((int)size.x, (int)size.y);
    app.bloomChanged = true;
  }
#else
  if (IsWindowResized())
    app.bloomChanged = true;
  handleKeys();
#endif

  if (app.wantedDrawing != NO_DRAWING) {
    loadDrawing(app.wantedDrawing);
    app.wantedDrawing = NO_DRAWING;
  }

  // a tab that was in the background should not jump ahead
  double delta_time = fmin(GetFrameTime(), 0.1);

  // while drawing, everything else waits
  if (!app.sketching && app.drawing != NO_DRAWING) {
    double speed =
        settings.speed / (NORMAL_TIME_PERIOD * viewSlowdown(&app.view));
    app.cycloid.numCycles = settings.cycloids;
    updateCycloid(&app.cycloid, delta_time * speed);

    if (app.trailsChanged) {
      updateTrails(&app.trails, &app.cycloid, MAX_TRAILS);
      app.trailsChanged = false;
      app.bloomChanged = true;
    }

    if (!settings.instant) {
      if (!isInkDone(&app.ink, &app.trails))
        app.bloomChanged = true;
      updateInk(&app.ink, &app.trails, &app.cycloid,
                FADE_SECONDS * speed * TRAIL_POINTS, delta_time);
    }
  }

  float zoom_before = app.view.zoom;
  updateView(&app.view, penPosition(), freeArea(), delta_time);
  if (app.view.zoom > 1.0f || app.view.zoom != zoom_before)
    app.bloomChanged = true;

  handleSketching();
}

// ---------------------------------------------------------------------------
// Draw
// ---------------------------------------------------------------------------

#if !defined(PLATFORM_WEB)
static void drawText(Color color) {
  const char *lines[] = {
      TextFormat("Cycloids: %d   (A more, D less)", settings.cycloids),
      TextFormat("Trails: %d   (W more, S less)", settings.trails),
      settings.instant ? "Tracing: instant   (I)" : "Tracing: live   (I)",
      "SPACE zoom    N next drawing    E erase",
      "L light or dark    C cycloids    O original",
      "Draw anything with the mouse"};
  for (int i = 0; i < (int)(sizeof(lines) / sizeof(lines[0])); i++)
    DrawText(lines[i], 24, 24 + 26 * i, 20, color);
}
#endif

static void draw() {
  const struct Theme *theme = settings.light ? &LIGHT : &DARK;
  float ratio = pixelRatio();
  bool tracing = app.drawing != NO_DRAWING && !app.sketching;

  if (tracing && app.bloomChanged) {
    beginBloom(&app.bloom, ratio);
    beginLineMode();
    if (settings.instant)
      drawTrails(&app.trails, settings.trails, app.view.camera, 2.4f * ratio);
    else
      drawInk(&app.ink, &app.trails, &app.cycloid, settings.trails,
              app.view.camera, 2.4f * ratio);
    endLineMode();
    endBloom(&app.bloom);
    app.bloomChanged = false;
  }

  BeginDrawing();
  ClearBackground(theme->background);

  beginLineMode();
  if (app.sketching)
    drawSketch(&app.draft, app.view.camera, 2.4f * ratio, theme->trail);
  if (tracing && settings.showDrawing)
    drawSketch(&app.sketch, app.view.camera, 1.3f * ratio, theme->drawing);
  if (tracing && settings.showCycloids) {
    // with the whole trail there already, the cycloids are barely visible
    float opacity = settings.instant ? 0.22f : 1.0f;
    drawCycloid(&app.cycloid, app.view.camera, ratio,
                ColorAlpha(theme->circle, opacity * theme->circle.a / 255.0f),
                ColorAlpha(theme->arm, opacity * theme->arm.a / 255.0f));
  }
  endLineMode();

  if (tracing)
    drawBloom(&app.bloom, theme->trail, settings.glow, settings.light);

#if !defined(PLATFORM_WEB)
  drawText(theme->text);
#endif
  EndDrawing();
}

static void nextFrame() {
  update();
  draw();
}

int main(void) {
#if defined(PLATFORM_WEB)
  Vector2 size = canvasSize();
  InitWindow((int)size.x, (int)size.y, "Fourier Series");
#else
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Fourier Series");
  SetTargetFPS(MAX_FPS);
#endif

  loadLines();
  app.cycloid = createCycloid(settings.cycloids, (Vector2){0, 0});
  app.trails = createTrails();
  app.ink = createInk();
  app.bloom = createBloom();
  app.sketch = createSketch();
  app.draft = createSketch();
  bool zoomed = app.view.zoomed;
  app.view = createView((Vector2){SCREEN_WIDTH, SCREEN_HEIGHT});
  app.view.zoomed = zoomed;

#if defined(PLATFORM_WEB)
  emscripten_set_main_loop(nextFrame, 0, true);
#else
  while (!WindowShouldClose())
    nextFrame();
#endif

  freeSketch(&app.draft);
  freeSketch(&app.sketch);
  freeBloom(&app.bloom);
  freeInk(&app.ink);
  freeTrails(&app.trails);
  freeCycloid(&app.cycloid);
  unloadLines();
  CloseWindow();
  return 0;
}
