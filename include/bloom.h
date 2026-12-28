// bloom.h
// Note: Makes the trails glow. They are drawn on a texture of their own, which
// is blurred and added on top of everything else.

#ifndef FOURIER_SERIES_BLOOM_H
#define FOURIER_SERIES_BLOOM_H

#include "raylib.h"

struct Bloom {
  // how bright the trails are, sharp and then more and more blurred
  RenderTexture2D sharp;
  RenderTexture2D near[2];
  RenderTexture2D far[2];

  Shader blurShader;
  int blurStep;

  Shader glowShader;
  int glowNear, glowFar, glowColor, glowAmount, glowOnLight;
};

struct Bloom createBloom();

bool freeBloom(struct Bloom *bloom);

// draw the trails in between these two, in white
void beginBloom(struct Bloom *bloom, float pixelRatio);

void endBloom(struct Bloom *bloom);

void drawBloom(const struct Bloom *bloom, Color color, float amount,
               bool onLight);

#endif // FOURIER_SERIES_BLOOM_H
