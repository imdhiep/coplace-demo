#!/usr/bin/env bash
# Compiles the C++ core and the web entry points to web/colo.wasm.
# Needs clang, wasm-ld and the wasm32-wasi C/C++ libraries
# (Ubuntu: apt install clang lld wasi-libc libc++-dev-wasm32 libclang-rt-dev-wasm32).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
CORE="$HERE/../../core"
SYSROOT="${WASI_SYSROOT:-/usr}"
# Every core source except the file reading, which the browser does not have.
CORE_SOURCES=()
for f in "$CORE"/src/*.cpp; do
  [[ "$(basename "$f")" == "DatasetFiles.cpp" ]] || CORE_SOURCES+=("$f")
done

clang++ --target=wasm32-wasi --sysroot="$SYSROOT" -std=c++17 -O2 -fno-exceptions \
  -Wall -Wextra \
  -I"$CORE/include" -I"$SYSROOT/include/wasm32-wasi/c++/v1" \
  -mexec-model=reactor -Wl,--no-entry -Wl,--strip-all \
  "${CORE_SOURCES[@]}" "$HERE"/*.cpp \
  -o "$HERE/../colo.wasm"
echo "written web/colo.wasm"
