# Browser media normalization test
Run `test/browser_media_host/run.sh`. Requires Node.js + Playwright, available
Chromium, Python/Pillow and a C++17 compiler. Set `CHROMIUM_BIN` to an installed
Chromium executable if Playwright's own browser is unavailable. The development
workspace's independently installed browser is used when present. There are no
runtime device/browser dependencies on these test tools.

Tests execute the exact browser module on a live Chromium page, create
synthetic PNG, GIF (including disposal 3/transparent frames) fixtures, convert
to 240/80-pixel output, verify true frame/palette size adaptation and rejection
conditions, feed output through exact firmware MediaValidation.h, and
independently decode output via Pillow to inspect colors, margins, transparency
and animation timing. Pure LZW dictionary tests exercise size changes and resets.
Fixtures and converted outputs are removed by the test.
