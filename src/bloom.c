// bloom.c
// Note: Makes the trails glow. They are drawn on a texture of their own, which
// is blurred and added on top of everything else.

#include "../include/bloom.h"

#include "../include/lines.h"
#include "../include/shaders.h"

#include "rlgl.h"

// a gaussian over 9 pixels, in one direction. Reading in between two pixels
// gives a mix of both, so 5 reads are enough
static const char *BLUR_SHADER =
    FRAGMENT_SHADER_HEADER
    "VARYING vec2 fragTexCoord;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec2 blurStep;\n"
    "void main() {\n"
    "  vec2 a = 1.3846 * blurStep, b = 3.2308 * blurStep;\n"
    "  float sum = 0.2270 * TEXTURE(texture0, fragTexCoord).r;\n"
    "  sum += 0.3162 * TEXTURE(texture0, fragTexCoord + a).r;\n"
    "  sum += 0.3162 * TEXTURE(texture0, fragTexCoord - a).r;\n"
    "  sum += 0.0703 * TEXTURE(texture0, fragTexCoord + b).r;\n"
    "  sum += 0.0703 * TEXTURE(texture0, fragTexCoord - b).r;\n"
    "  FRAGMENT_COLOR = vec4(vec3(sum), 1.0);\n"
    "}\n";

// Light adds up on a dark background. On a light one there is nothing left to
// add to, so there the glow is a soft layer of the same color
static const char *GLOW_SHADER =
    FRAGMENT_SHADER_HEADER
    "VARYING vec2 fragTexCoord;\n"
    "uniform sampler2D texture0;\n"
    "uniform sampler2D nearTexture;\n"
    "uniform sampler2D farTexture;\n"
    "uniform vec3 color;\n"
    "uniform float amount;\n"
    "uniform float onLight;\n"
    "void main() {\n"
    "  float line = TEXTURE(texture0, fragTexCoord).r;\n"
    "  float near = TEXTURE(nearTexture, fragTexCoord).r;\n"
    "  float far = TEXTURE(farTexture, fragTexCoord).r;\n"
    "  float glow = amount * (0.9 * near + 1.6 * far);\n"
    "  vec3 hot = mix(color, vec3(1.0, 0.93, 0.80), 0.55 * line * line);\n"
    "  vec4 dark = vec4(hot * line + color * glow, 0.0);\n"
    "  vec4 light = vec4(color, clamp(line + 0.55 * glow, 0.0, 1.0));\n"
    "  FRAGMENT_COLOR = mix(dark, light, onLight);\n"
    "}\n";

struct Bloom createBloom() {
  struct Bloom bloom = {0};

  bloom.blurShader = LoadShaderFromMemory(0, BLUR_SHADER);
  bloom.blurStep = GetShaderLocation(bloom.blurShader, "blurStep");

  bloom.glowShader = LoadShaderFromMemory(0, GLOW_SHADER);
  bloom.glowNear = GetShaderLocation(bloom.glowShader, "nearTexture");
  bloom.glowFar = GetShaderLocation(bloom.glowShader, "farTexture");
  bloom.glowColor = GetShaderLocation(bloom.glowShader, "color");
  bloom.glowAmount = GetShaderLocation(bloom.glowShader, "amount");
  bloom.glowOnLight = GetShaderLocation(bloom.glowShader, "onLight");

  return bloom;
}

static void unloadTextures(struct Bloom *bloom) {
  if (bloom->sharp.id == 0)
    return;
  UnloadRenderTexture(bloom->sharp);
  for (int i = 0; i < 2; i++) {
    UnloadRenderTexture(bloom->near[i]);
    UnloadRenderTexture(bloom->far[i]);
  }
  bloom->sharp.id = 0;
}

bool freeBloom(struct Bloom *bloom) {
  unloadTextures(bloom);
  UnloadShader(bloom->blurShader);
  UnloadShader(bloom->glowShader);

  return true;
}

static RenderTexture2D loadTexture(float width, float height) {
  RenderTexture2D target = LoadRenderTexture(width < 1 ? 1 : (int)width,
                                             height < 1 ? 1 : (int)height);
  SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);
  SetTextureWrap(target.texture, TEXTURE_WRAP_CLAMP);
  return target;
}

void beginBloom(struct Bloom *bloom, float pixelRatio) {
  int width = GetRenderWidth(), height = GetRenderHeight();
  if (bloom->sharp.id == 0 || bloom->sharp.texture.width != width ||
      bloom->sharp.texture.height != height) {
    unloadTextures(bloom);
    bloom->sharp = loadTexture(width, height);
    // these do not get finer on a screen with small pixels, so that the glow
    // looks as wide on every screen
    float w = (float)width / pixelRatio, h = (float)height / pixelRatio;
    for (int i = 0; i < 2; i++) {
      bloom->near[i] = loadTexture(w / 2, h / 2);
      bloom->far[i] = loadTexture(w / 6, h / 6);
    }
  }

  BeginTextureMode(bloom->sharp);
  ClearBackground(BLACK);
}

// stretches a texture over all of the current target. Render textures are
// stored upside down, hence the negative height
static void drawWhole(Texture2D texture, float width, float height) {
  DrawTexturePro(
      texture,
      (Rectangle){0, 0, (float)texture.width, -(float)texture.height},
      (Rectangle){0, 0, width, height}, (Vector2){0, 0}, 0, WHITE);
}

static void blur(const struct Bloom *bloom, Texture2D from,
                 RenderTexture2D *steps) {
  Vector2 pixel = {1.0f / (float)steps[0].texture.width,
                   1.0f / (float)steps[0].texture.height};
  // sideways, then up and down, twice
  for (int i = 0; i < 4; i++) {
    RenderTexture2D to = steps[(i + 1) % 2];
    Vector2 step = (i % 2 == 0) ? (Vector2){pixel.x, 0} : (Vector2){0, pixel.y};

    BeginTextureMode(to);
    BeginShaderMode(bloom->blurShader);
    SetShaderValue(bloom->blurShader, bloom->blurStep, &step,
                   SHADER_UNIFORM_VEC2);
    drawWhole(from, (float)to.texture.width, (float)to.texture.height);
    EndShaderMode();
    EndTextureMode();

    from = to.texture;
  }
}

void endBloom(struct Bloom *bloom) {
  EndTextureMode();
  blur(bloom, bloom->sharp.texture, bloom->near);
  blur(bloom, bloom->near[0].texture, bloom->far);
}

void drawBloom(const struct Bloom *bloom, Color color, float amount,
               bool onLight) {
  float rgb[3] = {(float)color.r / 255.0f, (float)color.g / 255.0f,
                  (float)color.b / 255.0f};
  float on_light = onLight ? 1.0f : 0.0f;

  beginOpaqueBlend(!onLight);
  BeginShaderMode(bloom->glowShader);
  SetShaderValue(bloom->glowShader, bloom->glowColor, rgb, SHADER_UNIFORM_VEC3);
  SetShaderValue(bloom->glowShader, bloom->glowAmount, &amount,
                 SHADER_UNIFORM_FLOAT);
  SetShaderValue(bloom->glowShader, bloom->glowOnLight, &on_light,
                 SHADER_UNIFORM_FLOAT);
  SetShaderValueTexture(bloom->glowShader, bloom->glowNear,
                        bloom->near[0].texture);
  SetShaderValueTexture(bloom->glowShader, bloom->glowFar,
                        bloom->far[0].texture);
  drawWhole(bloom->sharp.texture, (float)GetScreenWidth(),
            (float)GetScreenHeight());
  EndShaderMode();
  endOpaqueBlend();
}
