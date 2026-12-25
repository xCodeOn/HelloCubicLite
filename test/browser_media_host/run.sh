#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")/../.."
d="$(mktemp -d)"
trap 'rm -rf "$d"' EXIT
python3 - "$d" <<'PY'
from PIL import Image,ImageDraw
from pathlib import Path
import sys,random
d=Path(sys.argv[1])
im=Image.new("RGBA",(321,160),(255,35,20,255))
ImageDraw.Draw(im).rectangle((130,0,190,159),fill=(0,220,50,255))
im.save(d/"input.png")
frames=[]
for n in range(6):
    f=Image.new('RGBA',(320,160),(0,0,0,0))
    draw=ImageDraw.Draw(f);draw.rectangle((8+30*n,35,70+30*n,110),fill=(255,120,0,255));draw.ellipse((140,35,190,90),fill=(0,100,255,255))
    frames.append(f)
frames[0].save(d/"source.gif",save_all=True,append_images=frames[1:],duration=[70,80,90,100,110,120],loop=0,disposal=[2,3,2,1,2,2],transparency=0)
rich=[]
for n in range(18):
    f=Image.new('RGB',(320,160),(20,20,32));draw=ImageDraw.Draw(f)
    for i in range(64):
        x=(i*17+n*7)%320;y=(i*11+n*9)%160
        draw.rectangle((x,y,x+12,y+12),fill=((i*43+n*22)%256,(i*67+n*5)%256,(i*99+n*30)%256))
    rich.append(f)
rich[0].save(d/"rich.gif",save_all=True,append_images=rich[1:],duration=100,loop=0,disposal=2)
(d/"broken.gif").write_bytes((d/"source.gif").read_bytes()[:50])
im.save(d/"animated.png",save_all=True,append_images=[Image.new("RGBA",im.size,(50,200,30,255))],duration=100,loop=0)
(d/"fake.jpg").write_text('<svg xmlns="http://www.w3.org/2000/svg"><image href="https://invalid.invalid/no"/></svg>')

PY
node test/browser_media_host/prepare.cjs "$d"
${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -Iinclude test/browser_media_host/firmware_accept.cpp -o "$d/firmware-accept"
"$d/firmware-accept" "$d"
python3 - "$d" <<'PY'
from PIL import Image,ImageSequence
from pathlib import Path
import sys,json
d=Path(sys.argv[1]);count=0
def check(v):
    global count
    assert v
    count+=1
summary=json.loads((d/"summary.json").read_text())
for item in summary:
    image=Image.open(d/item["file"]);info=item["info"]
    check(image.size==(info["width"],info["height"]))
    check(getattr(image,"n_frames",1)==info["frames"])
    initial_info=dict(image.info)
    total=0
    for frame in ImageSequence.Iterator(image):
        frame.load();total+=frame.info.get("duration",0)
        check(frame.size==image.size)
    if image.format=="GIF":
        check(total>0)
        check(initial_info.get("transparency") in (0,None))
        check(initial_info.get("loop")==0)
fit=Image.open(d/"fit.jpg");fill=Image.open(d/"fill.jpg")
check(max(fit.getpixel((120,0)))<10)
check(max(fill.getpixel((120,0)))>100)
check(fit.getpixel((120,120))[1]>150 and fill.getpixel((120,120))[1]>150)
# Validate actual composited GIF pixels (fit margins remain transparent; source
# opaque uniform interiors preserve color within 6-level GIF palette rounding).
original=list(f.convert("RGBA") for f in ImageSequence.Iterator(Image.open(d/"source.gif")))
converted=list(f.convert("RGBA") for f in ImageSequence.Iterator(Image.open(d/"normalized.gif")))
for src,out in zip(original,converted):
    check(out.getpixel((120,0))[3]==0)
    for x,y in [(15,50),(45,60),(100,70),(155,55),(180,70),(225,70),(280,50)]:
        samples=[src.getpixel((x+dx,y+dy)) for dx,dy in [(-2,0),(2,0),(0,-2),(0,2),(0,0)]]
        if all(c==samples[0] for c in samples):
            expected=samples[0];actual=out.getpixel((int(x*.75),60+int(y*.75)))
            check((actual[3]<128)==(expected[3]<128))
            if expected[3]>=128:check(max(abs(actual[i]-expected[i]) for i in range(3))<=27)
# Full-frame re-encoded animation retains the original total timing, including adaptive sampling.
for source,target in [("source.gif","normalized.gif"),("source.gif","weather.gif"),("rich.gif","small.gif")]:
    duration=lambda p: sum(f.info.get("duration",0) for f in ImageSequence.Iterator(Image.open(p)))
    check(duration(d/source)==duration(d/target))
print(f"{count} PASS / 0 FAIL (independent Pillow decode/color/timing)")
PY
