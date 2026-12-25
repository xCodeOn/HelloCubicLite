"""Relocate unchanged Arduino_GFX 1.6.4 YCbCr tables to ESP8266 flash.
Pinned input SHA256; fails closed on upstream changes; other targets keep original storage.
"""
from pathlib import Path
import hashlib, re
from SCons.Script import DefaultEnvironment

env=DefaultEnvironment()
libroot=Path(env.subst('$PROJECT_LIBDEPS_DIR'))/env.subst('$PIOENV')/'GFX Library for Arduino'/'src'
TABLES=('Y2I16','CR2R16','CR2G16','CB2G16','CB2B16','CLIPR','CLIPG','CLIPB','CLIPRBE','CLIPGBE','CLIPBBE')
MARKER='XCODEON_GFX_FLASH_STORAGE'
def patch_h(src):
 marker='''\n// xCodeOn: keep the original lookup values but avoid allocating these in ESP8266 RAM.\n#if defined(ESP8266)\n#include <pgmspace.h>\n#define XCODEON_GFX_FLASH_STORAGE PROGMEM\n#define XCODEON_GFX_READ_I16(table, index) static_cast<int16_t>(pgm_read_word(&(table)[(index)]))\n#define XCODEON_GFX_READ_U16(table, index) pgm_read_word(&(table)[(index)])\n#else\n#define XCODEON_GFX_FLASH_STORAGE\n#define XCODEON_GFX_READ_I16(table, index) ((table)[(index)])\n#define XCODEON_GFX_READ_U16(table, index) ((table)[(index)])\n#endif\n'''
 src=src.replace('#pragma once\n','#pragma once\n'+marker,1)
 for name in TABLES:
  old=name+'[] =';new=name+'[] XCODEON_GFX_FLASH_STORAGE =';assert src.count(old)==1,name;src=src.replace(old,new)
 return src

def patch_cpp(src):
 for name in TABLES:
  macro='XCODEON_GFX_READ_U16' if name.startswith('CLIP') else 'XCODEON_GFX_READ_I16'
  src=re.sub(r'\b'+name+r'\[([^\]]+)\]',lambda m:macro+'('+name+', '+m.group(1)+')',src)
 assert src.count('XCODEON_GFX_READ_')==12,src.count('XCODEON_GFX_READ_')
 return src

def apply(name,expected,fn):
 p=libroot/name;raw=p.read_bytes();s=raw.decode('utf-8');
 if MARKER in s or 'XCODEON_GFX_READ_' in s:
  # Idempotence: recover upstream text and recompute the deterministic transformation.
  if name=='YCbCr2RGB.h':
   recovered=re.sub(r'\n// xCodeOn: keep the original lookup values.*?\n#endif\n','\n',s, count=1,flags=re.S)
   recovered=recovered.replace('[] XCODEON_GFX_FLASH_STORAGE =','[] =')
   # Header original has a single blank line after pragma once; remove added blank if present.
   if hashlib.sha256(recovered.encode()).hexdigest()!=expected:
    recovered=recovered.replace('#pragma once\n\n\n','#pragma once\n\n',1)
  else:
   recovered=re.sub(r'XCODEON_GFX_READ_(?:I16|U16)\((\w+), ([^\)]+)\)',r'\1[\2]',s)
  assert hashlib.sha256(recovered.encode()).hexdigest()==expected and fn(recovered)==s,'Patched GFX file differs from expected: '+name
  return
 assert hashlib.sha256(raw).hexdigest()==expected,'Unexpected GFX dependency source: '+name
 p.write_bytes(fn(s).encode('utf-8'))

apply('YCbCr2RGB.h','5b75c28bf83a8eef05a85919c08175696e9920100f4b9736a759d6b6014458b7',patch_h)
apply('Arduino_DataBus.cpp','342d946717361402f7cf2d1af437ee796deadbcbe7bcfe84a29debff3d9d0f65',patch_cpp)
print('[xCodeOn] Verified/patched pinned Arduino_GFX 1.6.4 YCbCr tables into flash')
