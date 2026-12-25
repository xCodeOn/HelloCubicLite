#!/usr/bin/env python3
"""Extract exact raster methods from the locally installed, pinned GFX 1.6.4.
This generated build artifact is deliberately not vendored: source/provenance
remain the original PlatformIO dependency referenced by platformio.ini.
"""
from pathlib import Path
import re,sys
source=Path(sys.argv[1]);output=Path(sys.argv[2]);text=source.read_text(); names=['writeLine','writeSlashLine','drawLine','drawCircle','writeEllipseHelper','fillCircle','writeFillEllipseHelper','drawRoundRect','fillRoundRect','fillTriangle']
version=source.parents[1]/'library.properties';assert 'version=1.6.4' in version.read_text()
parts=['// Generated from pinned Arduino_GFX 1.6.4 Arduino_GFX.cpp, original authors Moon On Our Nation / Adafruit GFX-derived algorithms. See original dependency.','#define _diff(a,b) ((a)>(b)?(a)-(b):(b)-(a))','#define _swap_int16_t(a,b) std::swap(a,b)']
for name in names:
 start=text.index('void Arduino_GFX::'+name+'(');start_brace=text.index('{',start);depth=1;end=start_brace+1
 while depth and end<len(text):
  if text[end]=='{':depth+=1
  elif text[end]=='}':depth-=1
  end+=1
 assert depth==0,name
 parts.append(text[start:end].replace('Arduino_GFX::','',1))
parts+=['#undef _swap_int16_t','#undef _diff'];output.parent.mkdir(parents=True,exist_ok=True);output.write_text('\n'.join(parts)+'\n')
