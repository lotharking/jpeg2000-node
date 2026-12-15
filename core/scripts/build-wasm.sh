#!/usr/bin/env bash
#
# Builds the C converter (core/src/jp2_convert.c + OpenJPEG) as a WebAssembly
# module for the Node package. The result is a single self-contained JS file
# (the .wasm is embedded) written to lib/src/wasm/jp2.js.
#
# Requires Emscripten (emcc/emcmake) and CMake. If emcc is not installed but
# Docker is, the build runs inside the official emscripten/emsdk image.
#
#   core/scripts/build-wasm.sh            # build
#   OUT_DIR=/some/dir core/scripts/build-wasm.sh
#
set -euo pipefail

OPENJPEG_VERSION="2.5.3"
OPENJPEG_SHA256="368fe0468228e767433c9ebdea82ad9d801a3ad1e4234421f352c8b06e7aa707"
EMSDK_VERSION="${EMSDK_VERSION:-4.0.10}"

CORE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO_DIR="$(cd "$CORE_DIR/.." && pwd)"
BUILD_DIR="$CORE_DIR/build/wasm"
OUT_DIR="${OUT_DIR:-$REPO_DIR/lib/src/wasm}"

if ! command -v emcc >/dev/null 2>&1; then
  if command -v docker >/dev/null 2>&1; then
    echo "emcc not found, building inside emscripten/emsdk:${EMSDK_VERSION}" >&2
    case "$OUT_DIR" in
      "$REPO_DIR"/*) container_out="/src/${OUT_DIR#"$REPO_DIR"/}" ;;
      *) echo "OUT_DIR must be inside the repository when building with Docker" >&2; exit 1 ;;
    esac
    exec docker run --rm --platform linux/amd64 \
      -u "$(id -u):$(id -g)" \
      -v "$REPO_DIR":/src -w /src \
      -e OUT_DIR="$container_out" \
      "emscripten/emsdk:${EMSDK_VERSION}" \
      bash core/scripts/build-wasm.sh
  fi
  echo "error: Emscripten (emcc) is required. Install it from https://emscripten.org or install Docker." >&2
  exit 1
fi

sha256() {
  if command -v sha256sum >/dev/null 2>&1; then sha256sum "$1" | cut -d' ' -f1; else shasum -a 256 "$1" | cut -d' ' -f1; fi
}

mkdir -p "$BUILD_DIR" "$OUT_DIR"

# 1. Fetch and verify OpenJPEG sources (cached in core/build).
TARBALL="$CORE_DIR/build/openjpeg-${OPENJPEG_VERSION}.tar.gz"
SRC_DIR="$CORE_DIR/build/openjpeg-${OPENJPEG_VERSION}"
if [ ! -f "$TARBALL" ]; then
  curl -fsSL -o "$TARBALL.tmp" "https://github.com/uclouvain/openjpeg/archive/refs/tags/v${OPENJPEG_VERSION}.tar.gz"
  mv "$TARBALL.tmp" "$TARBALL"
fi
actual_sha="$(sha256 "$TARBALL")"
if [ "$actual_sha" != "$OPENJPEG_SHA256" ]; then
  echo "error: OpenJPEG checksum mismatch (expected $OPENJPEG_SHA256, got $actual_sha)" >&2
  rm -f "$TARBALL"
  exit 1
fi
if [ ! -d "$SRC_DIR" ]; then
  tar -xzf "$TARBALL" -C "$CORE_DIR/build"
fi

# 2. Build OpenJPEG as a static WebAssembly library.
OPJ_BUILD="$BUILD_DIR/openjpeg"
emcmake cmake -S "$SRC_DIR" -B "$OPJ_BUILD" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_FLAGS="-O3" \
  -DBUILD_SHARED_LIBS=OFF \
  -DBUILD_STATIC_LIBS=ON \
  -DBUILD_CODEC=OFF \
  -DBUILD_TESTING=OFF \
  -DBUILD_DOC=OFF \
  -DOPJ_USE_THREAD=OFF >/dev/null
cmake --build "$OPJ_BUILD" --parallel >/dev/null

OPJ_LIB="$(find "$OPJ_BUILD" -name 'libopenjp2.a' | head -n1)"
OPJ_CONFIG_DIR="$(dirname "$(find "$OPJ_BUILD" -name 'opj_config.h' | head -n1)")"

# 3. Link the converter into a single-file Node module.
EXPORTS="_malloc,_free,_jp2c_convert,_jp2c_result_status,_jp2c_result_error,_jp2c_result_data,_jp2c_result_size,_jp2c_result_width,_jp2c_result_height,_jp2c_result_channels,_jp2c_result_free"

emcc -O3 \
  -I"$CORE_DIR/src" -I"$CORE_DIR/third_party" \
  -I"$SRC_DIR/src/lib/openjp2" -I"$OPJ_CONFIG_DIR" \
  "$CORE_DIR/src/jp2_convert.c" "$OPJ_LIB" \
  --no-entry \
  -sMODULARIZE=1 \
  -sEXPORT_NAME=createJp2Module \
  -sENVIRONMENT=node \
  -sSINGLE_FILE=1 \
  -sFILESYSTEM=0 \
  -sALLOW_MEMORY_GROWTH=1 \
  -sINITIAL_MEMORY=16MB \
  -sMAXIMUM_MEMORY=4GB \
  -sSTACK_SIZE=1MB \
  -sNODEJS_CATCH_EXIT=0 \
  -sNODEJS_CATCH_REJECTION=0 \
  -sEXPORTED_FUNCTIONS="$EXPORTS" \
  -sEXPORTED_RUNTIME_METHODS=HEAPU8,UTF8ToString \
  -o "$OUT_DIR/jp2.js"

echo "Built $OUT_DIR/jp2.js ($(wc -c <"$OUT_DIR/jp2.js" | tr -d ' ') bytes) with OpenJPEG ${OPENJPEG_VERSION}"
