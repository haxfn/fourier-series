// shaders.h
// Note: Shaders are written once, for OpenGL ES 2 (web) and OpenGL 3.3
// (desktop). Start one with FRAGMENT_SHADER_HEADER, then use VARYING, TEXTURE
// and FRAGMENT_COLOR.

#ifndef FOURIER_SERIES_SHADERS_H
#define FOURIER_SERIES_SHADERS_H

#if defined(PLATFORM_WEB)
#define FRAGMENT_SHADER_HEADER                                                 \
  "#version 100\n"                                                             \
  "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"                                        \
  "precision highp float;\n"                                                   \
  "#else\n"                                                                    \
  "precision mediump float;\n"                                                 \
  "#endif\n"                                                                   \
  "#define VARYING varying\n"                                                  \
  "#define TEXTURE texture2D\n"                                                \
  "#define FRAGMENT_COLOR gl_FragColor\n"
#else
#define FRAGMENT_SHADER_HEADER                                                 \
  "#version 330\n"                                                             \
  "#define VARYING in\n"                                                       \
  "#define TEXTURE texture\n"                                                  \
  "#define FRAGMENT_COLOR finalColor\n"                                        \
  "out vec4 finalColor;\n"
#endif

#endif // FOURIER_SERIES_SHADERS_H
