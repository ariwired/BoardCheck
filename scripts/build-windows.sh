#!/usr/bin/env bash
set -euo pipefail

project="$(cd "$(dirname "$0")/.." && pwd)"
build="${BUILD_FOLDER:-$project/build}"
package="$project/dist/BoardCheck"

main() {
  if [[ "${1:-}" == "--help" ]]; then
    usage
    exit
  fi
  check_arm64_sysroot

  build_windows_programs "$@"
  build_32_bit_microcontroller_probe "$@"
  build_arm64_programs "$@"

  create_empty_package
  copy_programs
  copy_boards_and_documents
  strip_windows_programs
  strip_arm64_programs

  echo "Package ready in $package"
}

usage() {
  cat <<'TEXT'
Builds the Windows package in dist/BoardCheck, from Linux.

  ARM64_SYSROOT=/path/to/arm64-libraries scripts/build-windows.sh [cmake arguments]

Needs cmake, ninja, mingw-w64 (32 and 64 bits), clang and lld.

ARM64_SYSROOT is a folder with the system libraries of an ARM64 Linux. Use those of an old
distribution: the programs run on it and on newer ones, but not on older ones. With Docker, this
creates the folder arm64-libraries with those of Debian 11:

  docker run --rm -v "$PWD/arm64-libraries:/libraries" debian:bullseye-slim sh -ec '
    echo "deb http://deb.debian.org/debian bullseye main" > /etc/apt/sources.list
    dpkg --add-architecture arm64
    apt-get update
    cd /tmp
    apt-get download libc6:arm64 libc6-dev:arm64 linux-libc-dev:arm64 libgcc-s1:arm64 \
      libgcc-10-dev:arm64 libstdc++6:arm64 libstdc++-10-dev:arm64
    for package in *.deb; do dpkg -x "$package" /libraries; done'

BUILD_FOLDER changes where the intermediate files go. The default is build.
TEXT
}

check_arm64_sysroot() {
  if [[ -z "${ARM64_SYSROOT:-}" ]]; then
    fail "Set ARM64_SYSROOT to the folder with the ARM64 libraries"
  fi
  if [[ ! -d "$ARM64_SYSROOT" ]]; then
    fail "ARM64_SYSROOT is not a folder: $ARM64_SYSROOT"
  fi
}

fail() {
  echo "$1" >&2
  exit 1
}

build_windows_programs() {
  build_part windows "$@" \
    -DCMAKE_TOOLCHAIN_FILE="$project/cmake/mingw64.cmake"
}

# Pointers have 32 bits on the microcontrollers. Only a program with pointers of the same size
# measures the RAM that a model takes there.
build_32_bit_microcontroller_probe() {
  build_part windows32 "$@" \
    -DCMAKE_TOOLCHAIN_FILE="$project/cmake/mingw32.cmake" \
    -DBOARDCHECK_GUI=OFF \
    -DBOARDCHECK_ONNX=OFF
}

# These run on the emulated processor and, to calibrate, on the board itself.
build_arm64_programs() {
  build_part arm64 "$@" \
    -DCMAKE_TOOLCHAIN_FILE="$project/cmake/arm64.cmake" \
    -DARM64_SYSROOT="$(cd "$ARM64_SYSROOT" && pwd)" \
    -DBOARDCHECK_GUI=OFF \
    -DBOARDCHECK_MICRO=OFF
}

build_part() {
  local name="$1"
  shift
  cmake -S "$project" -B "$build/$name" -G Ninja "$@"
  cmake --build "$build/$name"
}

create_empty_package() {
  rm -rf "$package"
  mkdir -p "$package/arm64"
}

copy_programs() {
  cp "$build/windows/bin/boardcheck.exe" "$package/"
  cp "$build/windows/bin/boardcheck-probe.exe" "$package/"
  cp "$build/windows/bin/boardcheck-micro.exe" "$package/"
  cp "$build/windows/bin/onnxruntime.dll" "$package/"

  cp "$build/windows32/bin/boardcheck-micro.exe" "$package/boardcheck-micro32.exe"

  cp "$build/arm64/bin/boardcheck-probe" "$package/arm64/"
  cp "$build/arm64/bin/boardcheck-calibrate" "$package/arm64/"
  cp "$build/arm64/bin/libonnxruntime.so.1" "$package/arm64/"
}

copy_boards_and_documents() {
  cp -r "$project/boards" "$package/boards"
  cp "$project/docs/README.txt" "$package/"
  cp "$project/LICENSE" "$project/THIRD_PARTY.md" "$package/"
  cp -r "$build/windows/licenses" "$package/licenses"
}

strip_windows_programs() {
  x86_64-w64-mingw32-strip "$package"/{boardcheck,boardcheck-probe,boardcheck-micro}.exe
  i686-w64-mingw32-strip "$package/boardcheck-micro32.exe"
}

strip_arm64_programs() {
  if command -v llvm-strip >/dev/null; then
    llvm-strip "$package"/arm64/boardcheck-{probe,calibrate}
  else
    echo "Warning: llvm-strip not found; the ARM programs will be a little larger."
  fi
}

main "$@"
