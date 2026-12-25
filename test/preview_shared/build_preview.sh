#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Rebuild exact browser preview and its native reference using pinned WASI SDK 24.0.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
: "${WASI_SDK_PATH:?Set WASI_SDK_PATH to wasi-sdk-24.0-x86_64-linux (or another host package of SDK 24.0)}"
GFX_SRC=${GFX_SRC:-"$ROOT/.pio/libdeps/esp12e/GFX Library for Arduino/src/Arduino_GFX.cpp"}
OUT=${OUT:-"$ROOT/build/preview-shared"}
mkdir -p "$OUT"
python3 "$ROOT/test/preview_shared/extract_gfx_reference.py" "$GFX_SRC" "$OUT/GfxReference.inc"
COMMON=(-DXCODEON_REFERENCE_GFX -I"$ROOT/test/clockface_host" -I"$OUT" -I"$ROOT/include" "$ROOT/test/preview_shared/preview_bridge.cpp" "$ROOT/src/app/Timer.cpp")
"$WASI_SDK_PATH/bin/clang++" -std=c++17 -Oz -flto -fno-exceptions -fno-rtti -DXCODEON_WASM "${COMMON[@]}" -mexec-model=reactor -Wl,--strip-all -Wl,--gc-sections \
  -Wl,--export=preview_reset -Wl,--export=preview_buffer -Wl,--export=preview_text -Wl,--export=preview_number -Wl,--export=preview_render -Wl,--export=preview_pixels \
  -o "$ROOT/data/web/js/clockface-preview.wasm"
"${CXX:-g++}" -std=c++17 -O2 "${COMMON[@]}" -o "$OUT/preview-native"
sha256sum "$ROOT/data/web/js/clockface-preview.wasm" "$ROOT/data/web/js/clockface-preview.js"
printf 'Native reference: %s\n' "$OUT/preview-native"
