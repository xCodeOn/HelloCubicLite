#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
d="$(mktemp -d)"
trap 'rm -rf "$d"' EXIT
${CXX:-c++} -std=c++17 -O1 -Wall -Wextra -Wno-misleading-indentation -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude -Itest/screen_library_host test/screen_library_host/test.cpp src/app/ScreenLibrary.cpp src/app/ScreenLibraryRules.cpp -o "$d/test"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$d/test"
