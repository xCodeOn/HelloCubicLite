# xCodeOn 1.1.8 for HelloCubic-Lite

An independent Russian-language firmware for the GeekMagic HelloCubic-Lite (ESP8266, 4 MB flash, ST7789 240×240). This release focuses on local UI and network stability, a 4×4 screen designer, a shared C++/WebAssembly software display preview, clock/weather/media settings, schedules and local integrations. See the Russian QA report for exactly what was tested and remaining limitations. No physical cube was flashed during development.

## Upgrade
For an already working compatible xCodeOn RC3, 1.0.1, 1.0.2, 1.1.0, 1.1.1, 1.1.2, 1.1.3, 1.1.4, 1.1.5, 1.1.6 or 1.1.7 with LittleFS schema 2, first make and verify a private full 4 MB flash backup, then upload **firmware.bin only**. The web panel and WASM renderer are embedded. Do not select littlefs.bin for an ordinary upgrade: it replaces the filesystem containing user media/settings. First installation and recovery are described in INSTALL-RU.md and FLASH-RECOVERY-RU.md; confirm the exact hardware and a 3.3 V UART recovery path. Do not flash other hardware revisions.

Initial AP: MagicCube / 88888888, http://192.168.4.1/. This password is public and weak; set up only in a trusted network. Optional API token defaults to OFF. Without it, eligible LAN clients can control the cube. Never expose the device's HTTP port to the Internet. MQTT defaults to OFF and is intended for a trusted local broker; its transport is not TLS-encrypted.

## Package
- Source: C++, local HTML/CSS/JS/WASM, generators, pinned SDK/library versions, tests and licenses.
- BIN: firmware.bin, littlefs.bin and SHA256SUMS.
- Docs: installation, recovery, provenance, resource budget and QA.
- QA and Preview: reproducible software test evidence/screenshots, not a physical LCD photograph.

## Build
Install PlatformIO Core 6.2.0 in Source. Build with telemetry disabled:
```sh
export PLATFORMIO_SETTING_ENABLE_TELEMETRY=false
export PLATFORMIO_DISABLE_UPGRADE_CHECK=true
pio run -e esp12e
pio run -e esp12e -t buildfs
```
If the optional mkspiffs tool is requested, the pinned mklittlefs binary can be used directly, with geometry documented in BUILD-PROVENANCE.md. The WASM asset is supplied; regenerate it when changing the display renderer using test/preview_shared/build_preview.sh. The narrow Wi-Fi/TLS SDK patches are applied to project-build-local translation unit copies; the installed SDK is not modified globally.

Based on Times-Z/GeekMagic-Open-Firmware (GPL-3.0-or-later), commit a0c2ddcef4e76fa6eb040f6f544124763a2d85f5. Third-party notices and licenses are preserved. This is not official GeekMagic firmware.

## HTTPS memory in 1.1.3
The standard ESP8266 Arduino SDK 16 KiB cache / 48 KiB IRAM shared secondary heap moves record buffers out of DRAM without weakening TLS validation. If secondary allocation cannot fit, fetching is deferred with no fall back to plaintext or unbudgeted DRAM. Host tests use the reported 19.8 KB available DRAM; physical operation is not yet confirmed. No features were removed. Flash 98.8%, static DRAM 56.2%; this is not available runtime heap. See docs/QA-REPORT-RU.md. Screenshots are 1.1.2 software previews; visual design is unchanged.

## HTTPS diagnostics 1.1.4
Bounded timeouts are longer and the status identifies TCP, raw TLS error, timeout, HTTP code, malformed JSON and memory pressure. CA, hostname, clock validation and IRAM-only record buffers are retained. The physical TLS connection remains to be verified. Flash 99.0%, static DRAM 56.2%. See QA-REPORT-RU.md.

## 1.1.5 weather card
Temperature and degree glyphs use an 80% scale and a separate vertical band from the city label. Units are smaller. Shared WASM rebuilt; 80 geometry checks and 74 exact native/browser frames passed. New screenshot: Preview/Weather-1.1.5.png; earlier overview screenshots show 1.1.2.

## GIF memory fix 1.1.6
Full 12-bit LZW dictionary in separate IRAM (16 KiB), decoder shell 7752 bytes in DRAM; no unbudgeted DRAM fallback. Diagnostics expose free IRAM and largest block. Pinned AnimatedGIF 2.2.0 is patched by scripts/patch_gif_esp8266.py. Actual device playback remains to be verified.

## 1.1.7 — GIF
Up to 4096 frames; native-compatible GIFs are transferred unchanged, replaced pixels are never pre-cleared, scanline rendering is streamlined. Two supplied GIFs (230 and 201 frames) matched exactly through a complete loop. Physical playback speed is unverified.

## 1.1.8 — GIF FPS
Direct aligned RGB565_BE transfer over SPI, one address window for consecutive opaque rows, no forced extra delay on late frames. Actual/target FPS and frame time are available in diagnostics. Physical speed has not yet been measured.

## Preview

![Software preview, not a physical LCD](docs/preview/dashboard.png)

![Software preview, not a physical LCD](docs/preview/faces.png)

![Software preview, not a physical LCD](docs/preview/mobile.png)

![Weather card 1.1.8](docs/preview/Weather-1.1.5.png)
