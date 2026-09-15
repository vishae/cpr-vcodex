#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build/opf_parser"
BINARY="$BUILD_DIR/ContentOpfParserTest"

mkdir -p "$BUILD_DIR"

SOURCES=(
  "$ROOT_DIR/test/opf_parser/ContentOpfParserTest.cpp"
  "$ROOT_DIR/lib/Epub/Epub/parsers/ContentOpfParser.cpp"
  "$ROOT_DIR/lib/FsHelpers/FsHelpers.cpp"
)

# stubs/ must precede the real include dirs: it supplies host stand-ins for the
# Arduino/SdFat headers the parser pulls in (Print, HalStorage, Logging, WString).
CXXFLAGS=(
  -std=c++20
  -O2
  -Wall
  -Wextra
  -pedantic
  -I"$ROOT_DIR/test/opf_parser/stubs"
  -I"$ROOT_DIR/lib/Epub"
  -I"$ROOT_DIR/lib/Epub/Epub/parsers"
  -I"$ROOT_DIR/lib/XmlParserUtils"
  -I"$ROOT_DIR/lib/FsHelpers"
  -I"$ROOT_DIR/lib/Serialization"
  -I"$ROOT_DIR/lib"
  -I"$ROOT_DIR"
)

c++ "${CXXFLAGS[@]}" "${SOURCES[@]}" -lexpat -o "$BINARY"

# Run from the build dir: the parser writes a temp manifest index into its cache path.
cd "$BUILD_DIR"
"$BINARY" "$@"
