#!/bin/sh
# Writes viewer/placer.wasm, the core's placer for the viewer's page (DS-1349), from the sources, with the Emscripten
# CI's wasm-placer job pins (EMSDK_VERSION in .gitlab-ci.yml); the page carries that copy, and the job fails when a
# build of the sources differs from it.
#   tools/placer_wasm.sh [BUILD_DIR]      with emcmake on the PATH (source emsdk_env.sh first)
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
build=${1:-$root/build-placer}
emcmake cmake -S "$root" -B "$build" -DCMAKE_BUILD_TYPE=Release -DDRIFTCORE_BUILD_TESTS=OFF > /dev/null
cmake --build "$build" --target driftcore_placer -j "${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
cp "$build/placer.wasm" "$root/viewer/placer.wasm"
echo "viewer/placer.wasm: $(wc -c < "$root/viewer/placer.wasm") bytes"
