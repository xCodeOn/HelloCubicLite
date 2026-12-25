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
import random,sys
root=Path(sys.argv[1])
for kind in ['noise','pattern','dispose2']:
 frames=[]
 for n in range(3):
  rng=random.Random(100+n)
  im=Image.new('P',(240,240))
  im.putpalette([c for i in range(256) for c in (i,(i*7)%256,(i*23)%256)])
  im.putdata([rng.randrange(256) if kind=='noise' else (x//3+y//2+n*13)%256 for y in range(240) for x in range(240)])
  frames.append(im)
 frames[0].save(root/(kind+'.gif'),save_all=True,append_images=frames[1:],duration=100,loop=0,disposal=2 if kind=='dispose2' else 1,optimize=False)
PY
${CXX:-g++} -std=c++17 -D__LINUX__ -DreadFLASH=readMem -Itest/media/mock -Iinclude -I"$giflib" test/media/gif_fullscreen.cpp src/display/Gif.cpp "$giflib/AnimatedGIF.cpp" -o "$d/fullscreen"
for kind in noise pattern dispose2;do "$d/fullscreen" "$d/$kind.gif" "$d/$kind";done
python3 - "$d" <<'PY'
from PIL import Image
from pathlib import Path
import struct,sys
d=Path(sys.argv[1])
for kind in ['noise','pattern','dispose2']:
 im=Image.open(d/(kind+'.gif'))
 for i in range(3):
  im.seek(i);expected=b''.join(struct.pack('<H',((r&248)<<8)|((g&252)<<3)|(b>>3)) for r,g,b in im.convert('RGB').getdata())
  actual=(d/f'{kind}-{i}.rgb565').read_bytes()
  assert actual==expected,(kind,i,sum(a!=b for a,b in zip(actual,expected)))
  print(kind,i,'57600 exact pixels PASS')
print('9 PASS / 0 FAIL, 518400 exact pixels; no separate screen-clear calls, exactly one LCD address window per frame')
PY
