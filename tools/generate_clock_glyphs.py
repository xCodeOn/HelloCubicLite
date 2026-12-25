#!/usr/bin/env python3
"""Generate immutable 4-bit raster glyphs from DejaVu Sans (see licenses/)."""
from PIL import Image, ImageDraw, ImageFont
from pathlib import Path
FONT_DIR=Path('/usr/share/fonts/truetype/dejavu')
TARGET=Path(__file__).resolve().parents[1]/'include/display/ClockGlyphs.h'
chars=list(range(32,127))+list(range(160,256))+list(range(0x400,0x460))
digits=sorted(map(ord,'0123456789:.-+'))+[0xB0]
fonts=[('small','DejaVuSans.ttf',12,chars),('body','DejaVuSans.ttf',15,chars),('bold','DejaVuSans-Bold.ttf',18,chars),('medium','DejaVuSans.ttf',29,digits),('mediumThin','DejaVuSans-ExtraLight.ttf',29,digits),('mediumHeavy','DejaVuSans-Bold.ttf',29,digits),('main','DejaVuSans.ttf',49,digits),('mainThin','DejaVuSans-ExtraLight.ttf',49,digits),('mainHeavy','DejaVuSans-Bold.ttf',49,digits),('large','DejaVuSans.ttf',74,digits),('thin','DejaVuSans-ExtraLight.ttf',74,digits),('heavy','DejaVuSans-Bold.ttf',64,digits)]
out=['// Generated from DejaVu Sans, see licenses/ClockGlyphs-DejaVu.txt.','// Regenerate: python3 tools/generate_clock_glyphs.py','#pragma once','#include <Arduino.h>','namespace clockglyph {','struct Glyph { uint16_t code, offset; uint8_t w,h; int8_t x,y; uint8_t advance; };','struct Font { const Glyph* glyphs; const uint8_t* pixels; uint16_t count; };']
for name,filename,size,chars in fonts:
 f=ImageFont.truetype(str(FONT_DIR/filename),size)
 metadata=[]; blob=[]
 for cp in chars:
  char=chr(cp); x0,y0,x1,y1=f.getbbox(char,anchor='ls'); w=x1-x0;h=y1-y0
  offset=len(blob); adv=round(f.getlength(char))
  metadata.append((cp,offset,w,h,x0,y0,adv))
  if w and h:
   im=Image.new('L',(w,h));ImageDraw.Draw(im).text((-x0,-y0),char,font=f,fill=255,anchor='ls'); data=[(n+8)//17 for n in im.getdata()]
   for row in range(h):
    p=data[row*w:(row+1)*w]
    while len(p)%2:p.append(0)
    blob.extend((p[i]<<4)|p[i+1] for i in range(0,len(p),2))
 assert len(blob)<65536
 out.append(f'static const Glyph {name}Glyphs[] PROGMEM = {{')
 out.extend('  {'+','.join(map(str,m))+'},' for m in metadata);out.append('};')
 out.append(f'static const uint8_t {name}Pixels[] PROGMEM = {{')
 out.extend('  '+','.join(f'0x{x:02x}' for x in blob[i:i+24])+',' for i in range(0,len(blob),24));out.append('};')
 out.append(f'static constexpr Font {name} = {{{name}Glyphs,{name}Pixels,{len(metadata)}}};')
 print(name,len(metadata),len(blob))
out.append('} // namespace clockglyph\n');TARGET.write_text('\n'.join(out))
