#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build/reading_stats_json"
BINARY="$BUILD_DIR/ReadingStatsJsonTest"
ARDUINOJSON="$ROOT_DIR/.pio/libdeps/default/ArduinoJson/src"

if [[ ! -d "$ARDUINOJSON" ]]; then
  echo "ArduinoJson headers not found at $ARDUINOJSON — run a PlatformIO build first." >&2
  exit 1
fi

mkdir -p "$BUILD_DIR"

SOURCES=(
  "$ROOT_DIR/test/reading_stats_json/ReadingStatsJsonTest.cpp"
  "$ROOT_DIR/src/util/ReadingStatsJsonWriter.cpp"
)

# stubs/ first: ReadingStatsStore.h includes CrossPointSettings.h, which the
# serialiser never uses but the header needs to compile.
CXXFLAGS=(
  -std=c++20
  -O2
  -Wall
  -Wextra
  -pedantic
  -I"$ROOT_DIR/test/reading_stats_json/stubs"
  -I"$ROOT_DIR/src"
  -I"$ROOT_DIR/src/util"
  -I"$ARDUINOJSON"
  -I"$ROOT_DIR"
)

c++ "${CXXFLAGS[@]}" "${SOURCES[@]}" -o "$BINARY"

"$BINARY" "$@"
