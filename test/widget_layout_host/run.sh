#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")/../.."
d="$(mktemp -d)"
trap 'rm -rf "$d"' EXIT
${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude test/widget_layout_host/widget.cpp -o "$d/widget"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$d/widget"
