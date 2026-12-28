// lines.c
// Note: Smooth lines of any width, in screen coordinates. The lines that come
// with OpenGL are only 1 pixel wide on the web, and jagged in render textures.

#include "../include/lines.h"

#include "raymath.h"
#include "rlgl.h"

#include "../include/constants.h"
#include "../include/shaders.h"

#include "math.h"

#define MAX_LINE_POINTS (4 * TRAIL_POINTS)
// a point is skipped when the line would be this close to it anyway, in pixels
#define SKIP_DISTANCE 0.1f
// but never for longer than this
#define MAX_SKIP_LENGTH 24.0f

// texture coordinate x is the distance from the middle of the line in pixels,
// and y is half of the width of the line
static const char *LINE_SHADER =
    FRAGMENT_SHADER_HEADER
    "VARYING vec2 fragTexCoord;\n"
    "VARYING vec4 fragColor;\n"
    "void main() {\n"
    "  float coverage = fragTexCoord.y + 0.5 - abs(fragTexCoord.x);\n"
    "  float alpha = fragColor.a * clamp(coverage, 0.0, 1.0);\n"
    "  FRAGMENT_COLOR = vec4(fragColor.rgb, alpha);\n"
    "}\n";

static Shader lineShader;

static struct {
  Vector2 points[MAX_LINE_POINTS];
  unsigned char alphas[MAX_LINE_POINTS];
  int count;

  bool closed;
  float width;
  Color color;
  unsigned char alpha; // of the next points
} line;

void loadLines() { lineShader = LoadShaderFromMemory(0, LINE_SHADER); }

void unloadLines() { UnloadShader(lineShader); }

void beginOpaqueBlend(bool additive) {
  rlSetBlendFactorsSeparate(additive ? RL_ONE : RL_SRC_ALPHA,
                            additive ? RL_ONE : RL_ONE_MINUS_SRC_ALPHA, RL_ONE,
                            RL_ONE_MINUS_SRC_ALPHA, RL_FUNC_ADD, RL_FUNC_ADD);
  BeginBlendMode(BLEND_CUSTOM_SEPARATE);
}

void endOpaqueBlend() { EndBlendMode(); }

void beginLineMode() {
  beginOpaqueBlend(false);
  BeginShaderMode(lineShader);
  rlDisableBackfaceCulling(); // lines can turn either way
}

void endLineMode() {
  EndShaderMode(); // draws everything until now
  rlEnableBackfaceCulling();
  endOpaqueBlend();
}

void beginLine(bool closed, float width, Color color) {
  line.count = 0;
  line.closed = closed;
  line.width = width;
  line.color = color;
  line.alpha = color.a;
}

void setLineOpacity(float opacity) {
  line.alpha = (unsigned char)(opacity * (float)line.color.a + 0.5f);
}

// a straight line from `start` to `end` passes by `middle` close enough
static bool isSkippable(Vector2 start, Vector2 middle, Vector2 end) {
  Vector2 whole = Vector2Subtract(end, start);
  Vector2 part = Vector2Subtract(middle, start);
  float length = Vector2Length(whole);
  if (length > MAX_SKIP_LENGTH)
    return false;

  float along = Vector2DotProduct(whole, part);
  if (along < 0 || along > length * length) // turns back
    return false;
  return fabsf(whole.x * part.y - whole.y * part.x) <= SKIP_DISTANCE * length;
}

void addLinePoint(Vector2 point) {
  if (line.count > 0 &&
      Vector2DistanceSqr(point, line.points[line.count - 1]) < 1e-6f)
    return; // has no direction

  if (line.count >= 2 && isSkippable(line.points[line.count - 2],
                                     line.points[line.count - 1], point))
    line.count -= 1;
  if (line.count < MAX_LINE_POINTS) {
    line.points[line.count] = point;
    line.alphas[line.count] = line.alpha;
    line.count += 1;
  }
}

// sideways direction at a point, longer at corners so that the width stays same
static Vector2 cornerNormal(Vector2 before, Vector2 after) {
  Vector2 sum = Vector2Add(before, after);
  float length_squared = Vector2LengthSqr(sum);
  if (length_squared < 1.0f) // a sharp turn back, a joint would be too long
    return after;
  return Vector2Scale(sum, 2.0f / length_squared);
}

static Vector2 segmentNormal(Vector2 start, Vector2 end) {
  Vector2 direction = Vector2Normalize(Vector2Subtract(end, start));
  return (Vector2){-direction.y, direction.x};
}

bool isOffScreen(Vector2 a, Vector2 b, float margin) {
  float right = (float)GetScreenWidth() + margin;
  float bottom = (float)GetScreenHeight() + margin;
  return (a.x < -margin && b.x < -margin) || (a.x > right && b.x > right) ||
         (a.y < -margin && b.y < -margin) || (a.y > bottom && b.y > bottom);
}

void endLine() {
  int count = line.count;
  if (count < 2)
    return;

  const Vector2 *points = line.points;
  int segments = line.closed ? count : count - 1;

  float half_width = 0.5f * line.width;
  float reach = half_width + 1.0f; // one more pixel for the smooth edge

  Vector2 normal = segmentNormal(points[0], points[1]);
  Vector2 previous =
      line.closed ? segmentNormal(points[count - 1], points[0]) : normal;
  Vector2 start_side = cornerNormal(previous, normal);

  for (int i = 0; i < segments; i++) {
    Vector2 start = points[i], end = points[(i + 1) % count];

    Vector2 next = normal;
    if (line.closed || i + 1 < segments)
      next = segmentNormal(end, points[(i + 2) % count]);
    Vector2 end_side = cornerNormal(normal, next);
    // at a sharp turn back, this segment ends straight
    if (Vector2DotProduct(end_side, normal) <= 0.0f)
      end_side = normal;

    if (!isOffScreen(start, end, 2.0f * reach)) {
      Vector2 s = Vector2Scale(start_side, reach);
      Vector2 e = Vector2Scale(end_side, reach);

      rlCheckRenderBatchLimit(4);
      rlSetTexture(rlGetTextureIdDefault());
      rlBegin(RL_QUADS);
      Color color = line.color;
      rlColor4ub(color.r, color.g, color.b, line.alphas[i]);
      rlTexCoord2f(reach, half_width);
      rlVertex2f(start.x + s.x, start.y + s.y);
      rlTexCoord2f(-reach, half_width);
      rlVertex2f(start.x - s.x, start.y - s.y);
      rlColor4ub(color.r, color.g, color.b, line.alphas[(i + 1) % count]);
      rlTexCoord2f(-reach, half_width);
      rlVertex2f(end.x - e.x, end.y - e.y);
      rlTexCoord2f(reach, half_width);
      rlVertex2f(end.x + e.x, end.y + e.y);
      rlEnd();
    }

    start_side = cornerNormal(normal, next);
    normal = next;
  }
  rlSetTexture(0);
}

void drawCircleLine(Vector2 center, float radius, float width, Color color) {
  // enough corners to stay within a fifth of a pixel of a real circle
  int corners = (int)ceilf(PI / acosf(1.0f - fminf(0.2f / radius, 1.0f)));
  if (corners < 8)
    corners = 8;
  if (corners > 720)
    corners = 720;

  beginLine(true, width, color);
  for (int i = 0; i < corners; i++) {
    float angle = 2.0f * PI * (float)i / (float)corners;
    addLinePoint((Vector2){center.x + radius * cosf(angle),
                           center.y + radius * sinf(angle)});
  }
  endLine();
}
