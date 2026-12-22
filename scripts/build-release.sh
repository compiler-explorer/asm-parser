#!/usr/bin/env bash
#
# Profile-guided Release build, as shipped for Linux: build instrumented, run it on some captured
# objdump output, then rebuild using the profile.
#
# Usage: scripts/build-release.sh [build directory]    (default: build-release)
#
# Uses CC and CXX, which must be GCC. conan must be on PATH. The build directory is deleted first.
#
set -euo pipefail

cd "$(dirname "${BASH_SOURCE[0]}")/.."
BUILD_DIR="${1:-build-release}"

build() {
  local flags="$1"
  shift
  cmake -B "$BUILD_DIR" -S . -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS=$flags"
  cmake --build "$BUILD_DIR" --parallel "$(nproc)" "$@"
}

rm -rf "$BUILD_DIR"
build "-fprofile-generate" --target asm-parser

for input in gcc12_bin_fmt_O2_flto example-llvm-objdump; do
  "$BUILD_DIR/src/asm-parser" -stdin -binary -plt < "resources/$input.asm" > /dev/null
  "$BUILD_DIR/src/asm-parser" -stdin -binary -plt -library_functions < "resources/$input.asm" > /dev/null
done

# The profile is written next to the object files, where the second build looks for it.
# The tests have no profile, as they aren't part of the instrumented build.
build "-fprofile-use -Wno-missing-profile"
