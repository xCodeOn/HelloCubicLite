#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")/../.."
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
giflib="${ANIMATED_GIF_SRC:-.pio/libdeps/esp12e/AnimatedGIF/src}"
python3 - "$d" <<'PY'
from PIL import Image
from pathlib import Path
import sys
d=Path(sys.argv[1])
a=Image.new('P',(240,240))
a.putpalette([x for i in range(256) for x in (i,255-i,(i*5)%256)])
a.putdata([(y*13+x*3)%256 for y in range(240) for x in range(240)])
a.save(d/'interlaced.gif',interlace=True)
assert a.width==240
PY
node - "$d" <<'JS'
const fs=require('fs'),f=require('./data/web/js/media-tools.js');
if(!f.parseGif(fs.readFileSync(process.argv[2]+'/interlaced.gif')).frames[0].interlaced)throw Error('not interlaced');
JS
${CXX:-g++} -std=c++17 -O2 -D__LINUX__ -DreadFLASH=readMem -Itest/media/mock -Iinclude -I"$giflib" test/media/gif_interlace.cpp src/display/Gif.cpp "$giflib/AnimatedGIF.cpp" -o "$d/verify"
"$d/verify" "$d/interlaced.gif" "$d/interlaced.raw"
python3 - "$d" <<'PY'
from PIL import Image
from pathlib import Path
import struct,sys
d=Path(sys.argv[1])
exp=b''.join(struct.pack('<H',((r&248)<<8)|((g&252)<<3)|(b>>3)) for r,g,b in Image.open(d/'interlaced.gif').convert('RGB').getdata())
assert exp==(d/'interlaced.raw').read_bytes()
print('1 PASS / 0 FAIL: all 57600 interlaced RGB565 pixels exact')
PY
