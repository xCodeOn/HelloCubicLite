#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")/../.."
d="$(mktemp -d)"
trap 'rm -rf "$d"' EXIT
python3 - "$d" <<'PY'
from PIL import Image,ImageDraw
from pathlib import Path
import sys
d=Path(sys.argv[1])
im=Image.new("RGB",(240,240));p=im.load()
for y in range(240):
    for x in range(240):
        p[x,y]=((x*3+y*5)%256,(x*7+y*11)%256,(x*13+y*17)%256)
im.save(d/"rgb.jpg",quality=89)
Image.new("L",(17,19),128).save(d/"gray.jpg")
Image.new("RGB",(17,19),(255,0,0)).save(d/"red444.jpg",quality=100,subsampling=0)
Image.new("RGB",(239,237),(0,255,0)).save(d/"green422.jpg",quality=100,subsampling=1)
Image.new("RGB",(240,1),(0,0,255)).save(d/"blue420.jpg",quality=100,subsampling=2)
Image.new("RGB",(40,40)).save(d/"progressive.jpg",progressive=True)
Image.new("RGB",(241,24)).save(d/"oversize.jpg")
Image.new("P",(32,20),0).save(d/"single.gif")
frames=[]
for n in range(3):
    f=Image.new("RGBA",(80,80),(0,0,0,0))
    ImageDraw.Draw(f).rectangle((n*8+4,10,n*8+18,24),fill=(255,110,40,255))
    frames.append(f)
frames[0].save(d/"animate.gif",save_all=True,append_images=frames[1:],duration=[70,80,90],loop=0,disposal=2,transparency=0)
frames[0].save(d/"restore.gif",save_all=True,append_images=frames[1:],duration=80,loop=0,disposal=3)
Image.new("P",(240,241)).save(d/"oversize.gif")
PY
${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude test/media/media_validation.cpp -o "$d/verify"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$d/verify" "$d"
giflib="${ANIMATED_GIF_SRC:-.pio/libdeps/esp12e/AnimatedGIF/src}"
if [[ -f "$giflib/AnimatedGIF.cpp" ]]; then
 ${CXX:-c++} -std=c++17 -D__LINUX__ -DreadFLASH=readMem -Itest/media/mock -Iinclude -I"$giflib" test/media/gif_playback.cpp src/display/Gif.cpp "$giflib/AnimatedGIF.cpp" -o "$d/playback"
 "$d/playback" "$d"
fi

jpgsrc="${TJPG_DECODER_SRC:-.pio/libdeps/esp12e/TJpg_Decoder/src}"
if [[ -f "$jpgsrc/tjpgd.c" ]]; then
 ${CC:-cc} -std=c99 -O2 -I"$jpgsrc" -c "$jpgsrc/tjpgd.c" -o "$d/tjpgd.o"
 ${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -I"$jpgsrc" test/media/jpeg_decode.cpp "$d/tjpgd.o" -o "$d/jpeg"
 "$d/jpeg" "$d"
fi
mkfs="${MKLITTLEFS_BIN:-../.pio-core/packages/tool-mklittlefs/mklittlefs}"
if [[ -x "$mkfs" ]]; then
 mkdir -p "$d/fs-in/gif" "$d/fs-out"
 cp "$d/rgb.jpg" "$d/fs-in/gif/Ёжик + 1.JPG"
 cp "$d/animate.gif" "$d/fs-in/gif/Море-01.gif"
 cp "$d/single.gif" "$d/fs-in/gif/яяяяяяяяяяa.gif"
 "$mkfs" -c "$d/fs-in" -b 8192 -p 256 -s 2072576 "$d/littlefs.bin" >/dev/null
 "$mkfs" -u "$d/fs-out" -b 8192 -p 256 -s 2072576 "$d/littlefs.bin" >/dev/null
 python3 - "$d" <<'PY'
from pathlib import Path
import sys
root=Path(sys.argv[1])
a=root/"fs-in";b=root/"fs-out"
expected=sorted(p.relative_to(a) for p in a.rglob("*") if p.is_file())
observed=sorted(p.relative_to(b) for p in b.rglob("*") if p.is_file())
assert expected==observed,(expected,observed)
for name in expected:
    assert (a/name).read_bytes()==(b/name).read_bytes(),name
assert max(len(p.name.encode("utf-8")) for p in observed)==25
print("4 PASS / 0 FAIL (actual ESP8266 LittleFS pack/unpack, names and payload)")
PY
fi
lfsroot="${ESP8266_LITTLEFS_ROOT:-../.pio-core/packages/framework-arduinoespressif8266/libraries/LittleFS}"
if [[ -f "$lfsroot/src/lfs.c" && -f "$lfsroot/lib/littlefs/lfs.h" ]]; then
 ${CC:-cc} -std=c99 -O2 -I"$lfsroot/lib/littlefs" -c "$lfsroot/src/lfs.c" -o "$d/lfs.o"
 ${CC:-cc} -std=c99 -O2 -I"$lfsroot/lib/littlefs" -c "$lfsroot/src/lfs_util.c" -o "$d/lfs_util.o"
 ${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -DLFS_NAME_MAX=32 -I"$lfsroot/lib/littlefs" -Iinclude test/media/media_rename.cpp "$d/lfs.o" "$d/lfs_util.o" -o "$d/rename"
 "$d/rename"
fi
${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -Iinclude test/media/photo_wipe.cpp -o "$d/photo_wipe"
"$d/photo_wipe"
${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -Iinclude test/media/media_list_json.cpp -o "$d/media_list_json"
"$d/media_list_json" "$d/list.json"
python3 - "$d/list.json" <<'PY'
import json,sys
data=json.load(open(sys.argv[1]))
assert len(data["files"])==64 and data["truncated"] and data["playing"]
assert data["files"][63]["name"]=="Я63 + (x).gif" and data["current"]=="Ёжик + 1.JPG"
assert data["freeBytes"]==1972576
print("3 PASS / 0 FAIL (independent JSON parse of streamed 64-row list)")
PY
${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude test/media/media_runtime.cpp -o "$d/media_runtime"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$d/media_runtime"
if [[ -f "$giflib/AnimatedGIF.cpp" && -f "$jpgsrc/tjpgd.c" ]]; then
 ${CXX:-c++} -std=c++17 -D__LINUX__ -DARDUINO_ARCH_ESP8266 -DXCODEON_GIF_HOST_SPLIT -DreadFLASH=readMem -Itest/media/manager_mock -Iinclude -I"$giflib" -I"$jpgsrc" test/media/media_manager.cpp src/display/MediaManager.cpp src/display/Gif.cpp "$giflib/AnimatedGIF.cpp" "$d/tjpgd.o" -o "$d/manager"
 "$d/manager" "$d"
fi
${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude test/media/media_upload.cpp -o "$d/media_upload"
ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$d/media_upload"
${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -Iinclude test/media/media_settings_commit.cpp -o "$d/settings-commit"
"$d/settings-commit"
