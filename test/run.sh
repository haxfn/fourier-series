#!/usr/bin/env bash
# Runs test/testFourier.c with node, needs web/build.sh to have run before
set -euo pipefail
cd "$(dirname "$0")/.."

raylib=build-web/_deps
emcc -O2 -DPLATFORM_WEB -I"$raylib/raylib-src/src" test/testFourier.c src/*.c \
  "$raylib/raylib-build/raylib/libraylib.a" -sUSE_GLFW=3 -sNODERAWFS=1 \
  -sEXIT_RUNTIME=1 -sALLOW_MEMORY_GROWTH=1 -o build-web/testFourier.js
node build-web/testFourier.js
