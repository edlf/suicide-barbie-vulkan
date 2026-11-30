#!/usr/bin/env bash
# Builds the demo on Linux, and with --package packs it into build/package/SuicideBarbie-Linux.tar.gz.
# CMake 3.24+, the Vulkan headers and loader and glslc are taken from the system when present; whatever is missing is
# downloaded once into build/deps (a pinned, checksum-verified CMake and LunarG Vulkan SDK), so no root access is needed.
# A C/C++ compiler and the X11/Wayland and audio development headers SDL3 builds against must be installed, e.g. on Debian/Ubuntu:
#   sudo apt install build-essential libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev \
#                    libxkbcommon-dev libwayland-dev libasound2-dev libpulse-dev
#
# usage: ./build.sh [Release|Debug|RelWithDebInfo] [--package]

set -euo pipefail

readonly ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
readonly DEPS_FOLDER="$ROOT/build/deps"
readonly PACKAGE_FOLDER="$ROOT/build/package"

readonly CMAKE_VERSION=3.31.10
readonly CMAKE_ARCHIVE="cmake-$CMAKE_VERSION-linux-x86_64.tar.gz"
readonly CMAKE_URL="https://github.com/Kitware/CMake/releases/download/v$CMAKE_VERSION/$CMAKE_ARCHIVE"
readonly CMAKE_SHA256=3cb3dd247b6a1de2d0f4b20c6fd4326c9024e894cebc9dc8699758887e566ca7

readonly VULKAN_SDK_VERSION=1.4.335.0
readonly VULKAN_SDK_ARCHIVE="vulkansdk-linux-x86_64-$VULKAN_SDK_VERSION.tar.xz"
readonly VULKAN_SDK_URL="https://sdk.lunarg.com/sdk/download/$VULKAN_SDK_VERSION/linux/$VULKAN_SDK_ARCHIVE"
readonly VULKAN_SDK_SHA256=ccab8047f33ef848e3928c7fdd19987b35da3085ad20178f473acc230fa3c5f2

fail() {
  echo "build.sh: $*" >&2
  exit 1
}

parse_arguments() {
  BUILD_TYPE=Release
  MAKE_PACKAGE=false
  for argument in "$@"; do
    case "$argument" in
      Release|Debug|RelWithDebInfo|MinSizeRel) BUILD_TYPE="$argument" ;;
      --package) MAKE_PACKAGE=true ;;
      -h|--help) sed -n '2,9p' "${BASH_SOURCE[0]}"; exit 0 ;;
      *) fail "unknown argument '$argument' (see --help)" ;;
    esac
  done
}

# downloads a pinned archive into build/deps, verifies it and unpacks it there
fetch_dependency() {
  local url="$1" archive="$2" sha256="$3"
  local archive_path="$DEPS_FOLDER/$archive"
  mkdir -p "$DEPS_FOLDER"
  if [[ ! -f "$archive_path" ]]; then
    echo "Downloading $archive"
    curl -fL --retry 3 -o "$archive_path.part" "$url" || fail "could not download $url"
    mv "$archive_path.part" "$archive_path"
  fi
  echo "$sha256  $archive_path" | sha256sum --check --quiet || fail "checksum mismatch for $archive_path; delete it and retry"
  tar -xf "$archive_path" -C "$DEPS_FOLDER"
}

cmake_is_recent_enough() {
  command -v cmake >/dev/null || return 1
  local version
  version="$(cmake --version | sed -n 's/^cmake version \([0-9.]*\).*/\1/p')"
  [[ "$(printf '%s\n' 3.24 "$version" | sort -V | head -1)" == 3.24 ]]
}

select_cmake() {
  local bundled="$DEPS_FOLDER/cmake-$CMAKE_VERSION-linux-x86_64/bin"
  if cmake_is_recent_enough; then
    return
  fi
  if [[ ! -x "$bundled/cmake" ]]; then
    fetch_dependency "$CMAKE_URL" "$CMAKE_ARCHIVE" "$CMAKE_SHA256"
  fi
  export PATH="$bundled:$PATH"
}

system_has_vulkan_sdk() {
  if [[ -n "${VULKAN_SDK:-}" ]]; then
    return 0
  fi
  command -v glslc >/dev/null && [[ -f /usr/include/vulkan/vulkan.h ]] && ldconfig -p | grep -q 'libvulkan\.so '
}

select_vulkan_sdk() {
  local bundled="$DEPS_FOLDER/$VULKAN_SDK_VERSION/x86_64"
  if system_has_vulkan_sdk; then
    return
  fi
  if [[ ! -x "$bundled/bin/glslc" ]]; then
    fetch_dependency "$VULKAN_SDK_URL" "$VULKAN_SDK_ARCHIVE" "$VULKAN_SDK_SHA256"
  fi
  export VULKAN_SDK="$bundled"
  export PATH="$VULKAN_SDK/bin:$PATH"
}

build_folder() {
  echo "$ROOT/build/linux-${BUILD_TYPE,,}"
}

build_demo() {
  local folder
  folder="$(build_folder)"
  local generator=()
  if command -v ninja >/dev/null; then
    generator=(-G Ninja)
  fi
  if [[ -f "$folder/CMakeCache.txt" ]]; then
    generator=()
  fi
  # configured on every build, so the source globs in CMakeLists.txt see files that were added or removed
  cmake -S "$ROOT" -B "$folder" "${generator[@]}" -DCMAKE_BUILD_TYPE="$BUILD_TYPE"
  cmake --build "$folder" --parallel "$(nproc)"
}

package_demo() {
  local folder
  folder="$(build_folder)"
  cpack --config "$folder/CPackConfig.cmake" -B "$PACKAGE_FOLDER"
  rm -rf "$PACKAGE_FOLDER/_CPack_Packages"
  echo "Packaged $PACKAGE_FOLDER/SuicideBarbie-Linux.tar.gz"
}

main() {
  parse_arguments "$@"
  select_cmake
  select_vulkan_sdk
  echo "Using $(cmake --version | head -1), Vulkan SDK: ${VULKAN_SDK:-system}"
  build_demo
  if [[ "$MAKE_PACKAGE" == true ]]; then
    package_demo
  fi
  echo "Built $(build_folder)/bin/SuicideBarbie; run it from the BarbieData folder:"
  echo "  cd \"$ROOT/BarbieData\" && \"$(build_folder)/bin/SuicideBarbie\""
}

main "$@"
