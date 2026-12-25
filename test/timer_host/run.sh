#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")/../.."
d="$(mktemp -d)"
trap 'rm -rf "$d"' EXIT
${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude src/app/Timer.cpp test/timer_host/timer.cpp -o "$d/timer"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$d/timer"
