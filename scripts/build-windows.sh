#!/usr/bin/env bash
set -euo pipefail

usage() {
  cat <<'TEXT'
Builds the Windows package in dist/BoardCheck, from Linux.

  ARM64_SYSROOT=/path/to/arm64-libraries scripts/build-windows.sh [cmake arguments]

Needs cmake, ninja, mingw-w64 (32 and 64 bits), clang and lld.

ARM64_SYSROOT is a folder with the system libraries of an ARM64 Linux. Use those of an old
distribution: the programs run on it and on newer ones, but not on older ones.
BUILD_FOLDER changes where the intermediate files go. The default is build.
TEXT
}

if [[ "${1:-}" == "--help" ]]; then
  usage
  exit
fi

project="$(cd "$(dirname "$0")/.." && pwd)"
build="${BUILD_FOLDER:-$project/build}"
package="$project/dist/BoardCheck"
: "${ARM64_SYSROOT:?Set ARM64_SYSROOT to the folder with the ARM64 libraries}"

build_part() {
  local name="$1"; shift
  cmake -S "$project" -B "$build/$name" -G Ninja "$@"
  cmake --build "$build/$name"
}

build_part windows "$@" -DCMAKE_TOOLCHAIN_FILE="$project/cmake/mingw64.cmake"
build_part windows32 "$@" -DCMAKE_TOOLCHAIN_FILE="$project/cmake/mingw32.cmake" \
  -DBOARDCHECK_GUI=OFF -DBOARDCHECK_ONNX=OFF
build_part arm64 "$@" -DCMAKE_TOOLCHAIN_FILE="$project/cmake/arm64.cmake" \
  -DARM64_SYSROOT="$ARM64_SYSROOT" -DBOARDCHECK_GUI=OFF -DBOARDCHECK_MICRO=OFF

rm -rf "$package"
mkdir -p "$package/arm64"
cp "$build"/windows/bin/{boardcheck.exe,boardcheck-probe.exe,boardcheck-micro.exe,onnxruntime.dll} "$package/"
cp "$build/windows32/bin/boardcheck-micro.exe" "$package/boardcheck-micro32.exe"
cp "$build"/arm64/bin/{boardcheck-probe,boardcheck-calibrate,libonnxruntime.so.1} "$package/arm64/"
cp -r "$project/boards" "$package/boards"
cp "$project/LICENSE" "$project/THIRD_PARTY.md" "$package/"
cp -r "$build/windows/licenses" "$package/licenses"
cp "$project/docs/LEIA-ME.txt" "$package/"

x86_64-w64-mingw32-strip "$package"/{boardcheck,boardcheck-probe,boardcheck-micro}.exe
i686-w64-mingw32-strip "$package/boardcheck-micro32.exe"
llvm-strip "$package"/arm64/boardcheck-{probe,calibrate} 2>/dev/null ||
  echo "Warning: llvm-strip not found; the ARM programs will be a little larger."

echo "Package ready in $package"
