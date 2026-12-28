#!/usr/bin/env bash
# Builds the web version into build-web/site, ready to be served or deployed.
#
# Needs cmake, and emscripten (made with 4.0.13) activated in this shell:
# https://emscripten.org/docs/getting_started/downloads.html
#
#   ./web/build.sh
#   python3 -m http.server --directory build-web/site
set -euo pipefail
cd "$(dirname "$0")/.."

emcmake cmake -DPLATFORM=Web -DCMAKE_BUILD_TYPE=Release -S . -B build-web
cmake --build build-web --parallel

mkdir -p build-web/site
cp build-web/fourier_series.html build-web/site/index.html
cp build-web/fourier_series.{js,wasm,data} build-web/site/
if [ -f web/preview.png ]; then cp web/preview.png build-web/site/; fi

ls -l build-web/site
