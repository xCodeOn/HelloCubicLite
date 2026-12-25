# Media validation and playback tests
Run `test/media/run.sh` from any current working directory. Requires a C++17
compiler, Python 3 and Pillow. No device or network access required.

The first test compiles the exact `MediaValidation.h` from the firmware with
AddressSanitizer and UndefinedBehaviorSanitizer. Fixtures are deterministic,
generated in a temporary directory, and deleted at exit. LeakSanitizer is
disabled by default for execution under a traced sandbox; address and
undefined-behavior checks stay enabled.

If the exact pinned AnimatedGIF source has been installed by PlatformIO
(`.pio/libdeps/esp12e/AnimatedGIF/src`), a second test compiles the exact
firmware `src/display/Gif.cpp` together with the actual decoder and a minimal
host filesystem/LCD mock. An alternative path can be given via
`ANIMATED_GIF_SRC`. The library's Linux build defines `readMem` but references
an unavailable `readFLASH`; the host-only compiler define maps that unused
flash-memory code path to native memory. Firmware compilation uses unmodified
real ESP8266 dependencies.

The playback test asserts actual RGB565 output and untouched pixels outside
the region, transparent/disposal handling, frame delays, once-only playback,
loop playback through the millisecond timer wrap, and manual stop. It doesn't
establish timing or physical-display behavior on an actual HelloCubic device.

The filename suite exhaustively checks every D0/D1 UTF-8 pair for the exact
66 Russian uppercase/lowercase letters (including Ё/ё), byte-count limits,
embedded NUL, malformed UTF-8, percent encodings, controls and path separators.
Latin letters, ASCII digits/spaces and + - _ . () remain available. The limit
is 25 UTF-8 bytes including the filename extension, not 25 Cyrillic letters.

When the exact TJpg_Decoder dependency is present (`.pio/libdeps/esp12e/
TJpg_Decoder/src`, or `TJPG_DECODER_SRC`), a third test links its real
`tjpgd.c` using the 3500-byte embedded workspace and tests centered RGB565
pixel coverage with 240×240, 17×19 grayscale and RGB, odd-size 4:2:2 and
one-row 4:2:0 JPEGs. Invalid progressive/truncated JPEGs are rejected.
This verifies the decoder's actual callback rectangles and native RGB565
color, not physical LCD operation.

If `MKLITTLEFS_BIN` or the project-built ESP8266 `mklittlefs` package is
available, a fourth test packs and unpacks a real filesystem using the target
8192-byte blocks, 256-byte pages, 2,072,576-byte size. It verifies exact UTF-8
filenames, including a + sign and a 25-byte filename, and file bytes.
The test removes all generated fixtures and images.

Supported: standard baseline JPG (RGB/grayscale), GIF87a/GIF89a, up to 240×240
pixels, GIF transparency/disposal 0/1/2, plus custom weather GIF up to 80×80.
Progressive/lossless JPEG and GIF disposal 3/embedded plain-text extensions
are intentionally rejected: the ESP8266 can stream scanlines, but cannot hold a
115,200-byte previous RGB565 framebuffer. GIF structural validation checks
bounds, palette sizes, block lengths, trailer and frame count, not the entire
compressed pixel stream; malformed LZW is caught by the bounded decoder
during playback.

## Media rename transaction (1.0.1)

When ESP8266 framework source is installed (default
`../.pio-core/packages/framework-arduinoespressif8266/libraries/LittleFS` or
`ESP8266_LITTLEFS_ROOT`), a fifth test links the actual framework LittleFS
C implementation and `MediaRename.h`, with exactly the device block/cache
config and a RAM NOR-flash block device.

The tests cover real Unicode/plus, name byte bounds, same-name no-op,
case-only rename, legacy directory preservation, conflicts across both
directories, ambiguous duplicate sources, malformed names, unknown or
directory sources, format-extension mismatch, active playback/assigned
weather guards, unchanged bytes and zero flash mutations on rejected
operations. For actual power-loss transaction evidence, the harness tests
before, after and partially completed (“torn”) program/erase/sync operations,
both for a fresh rename and for a rename that forces metadata compaction.
The flash bytes are remounted and checked for exactly one valid old/new
pathname and intact target and unrelated file bytes. These synthetic cut
patterns do not replace physical flash brownout or endurance testing.

HTTP `POST /api/v1/media/rename` accepts `{"name":"old.jpg","newName":"new.jpg"}`.
The original type must match and neither destination directory may contain
the requested new name. The current media playback and configured weather GIF
are protected until stopped/deselected. Renaming is not a Settings operation.
A storage failure can have an ambiguous commit result; refresh the list rather
than retrying blindly. Individual download uses the already-supported binary
`GET /api/v1/media/file?name=<URL-encoded name>` and a browser download,
preserving the bytes and basename.

## 1.1.6: раздельная куча GIF
Перед host-тестами выполнить сборку PlatformIO, которая применяет проверенный патч AnimatedGIF 2.2.0. Для проверки полноэкранных кадров с 256 цветами и полным 12-битным словарём: `bash test/media/fullscreen_compare.sh`. Уровень записи LCD сверяется с независимым Pillow RGB565 для шести кадров 240×240. `bash test/media/run.sh` проверяет также модель 19 800 байт DRAM / 16 600 максимальный блок и отказ при малом IRAM с восстановлением. Физический ESP8266 не моделируется.
