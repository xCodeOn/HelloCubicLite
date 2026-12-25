"""Pinned AnimatedGIF 2.2.0: external packed LZW dictionary for ESP8266.
Source remains Apache-2.0; only the full 12-bit RAW dictionary storage changes.
The separate 32-bit words are safe for aligned instruction-RAM reads/writes.
"""
from pathlib import Path
import hashlib,sys
EXPECTED={
 'AnimatedGIF.h':'44893081adc55d9c5c63eaebf32ba9197d95c0e325d741db0b3550ad6a750246',
 'gif.inl':'1b714e5e9803e3f12fe5de06aab73989e4347168f6359d0c9f846a2bf72e8376',
}
def sha(b):return hashlib.sha256(b).hexdigest()
def patch(name,s):
 def sub(a,b):
  nonlocal s
  assert s.count(a)==1,(name,a,s.count(a))
  s=s.replace(a,b)
 if name=='AnimatedGIF.h':
  sub('    unsigned short usGIFTable[1<<MAX_CODE_SIZE];\n    unsigned char ucGIFPixels[(PIXEL_LAST*2)];','    // xCodeOn: external full-size aligned packed dictionary (prefix, first, last).\n    volatile uint32_t *xcodeonDictionary;')
  sub('    int getCanvasWidth();','    void setDictionary(uint32_t* p) { _gif.xcodeonDictionary = p; }\n    int getCanvasWidth();')
 else:
  sub('    unsigned short *giftabs;\n    unsigned char *buf, *s, *pEnd, *gifpels;', '    volatile uint32_t *dict;\n    unsigned char *buf, *s, *pEnd;')
  sub('    giftabs = pPage->usGIFTable;\n    gifpels = &pPage->ucGIFPixels[PIXEL_LAST];','    dict = pPage->xcodeonDictionary;')
  sub('        *(--s) = gifpels[code];\n        code = giftabs[code];','        if (code >= (1u << MAX_CODE_SIZE)) { pPage->iError=GIF_BAD_FILE; return; }\n        const uint32_t entry=dict[code];\n        *(--s) = (uint8_t)(entry >> 24);\n        code = (uint16_t)entry;')
  sub('            return; /* Exit with error */','            pPage->iError=GIF_BAD_FILE; return; /* Exit with error */')
  sub('    unsigned short *giftabs, cc, eoi;', '    volatile uint32_t *dict;\n    unsigned short cc, eoi;')
  sub('    unsigned char c, *gifpels, *p;', '    unsigned char c, *p;')
  sub('    giftabs = pImage->usGIFTable;\n    gifpels = pImage->ucGIFPixels;', '    dict = pImage->xcodeonDictionary;\n    if (!dict || pImage->ucCodeStart < 2 || pImage->ucCodeStart > 8) { pImage->iError=GIF_BAD_FILE; return 1; }')
  sub('        gifpels[PIXEL_FIRST + i] = gifpels[PIXEL_LAST + i] = (unsigned short) i;\n        giftabs[i] = LINK_END;', '        dict[i] = LINK_END | ((uint32_t)i << 16) | ((uint32_t)i << 24);')
  sub('    memset(&giftabs[cc], LINK_UNUSED, sizeof(pImage->usGIFTable) - sizeof(giftabs[0])*cc);', '    for (i=cc; i<(1<<MAX_CODE_SIZE); ++i) dict[i]=LINK_UNUSED;')
  sub('    c = oldcode = code;\n    GIFMakePels(pImage, code);', '    if (code >= cc) { pImage->iError=GIF_BAD_FILE; return 1; }\n    c = oldcode = code;\n    GIFMakePels(pImage, code);\n    if (pImage->iError != GIF_SUCCESS) return 1;')
  sub('                    giftabs[nextcode] = oldcode;\n                    gifpels[PIXEL_FIRST + nextcode] = c; // oldcode pixel value\n                    gifpels[PIXEL_LAST + nextcode] = c = gifpels[PIXEL_FIRST + code];', '                    const uint8_t first=(code==nextcode)?c:(uint8_t)(dict[code]>>16);\n                    dict[nextcode]=(uint32_t)oldcode | ((uint32_t)c<<16) | ((uint32_t)first<<24);\n                    c=first;')
  sub('        if (code != eoi)\n        {\n                if (nextcode < nextlim)', '        if (code != eoi)\n        {\n                if (code >= (1u<<MAX_CODE_SIZE) || code > nextcode) { pImage->iError=GIF_BAD_FILE; return 1; }\n                if (nextcode < nextlim)')
  sub('            GIFMakePels(pImage, code);\n            oldcode = code;', '            GIFMakePels(pImage, code);\n            if (pImage->iError != GIF_SUCCESS) return 1;\n            oldcode = code;')
 return s

def run(root):
 for name,expected in EXPECTED.items():
  p=root/name;raw=p.read_bytes()
  # Installed archives are pinned; previously transformed files must match the
  # recorded transformed digest, not a loose marker.
  if sha(raw)==expected:
   updated=patch(name,raw.decode('utf-8')).encode('utf-8');p.write_bytes(updated)
  else:
   assert sha(raw)==PATCHED[name], 'Unexpected AnimatedGIF '+name
  print('[xCodeOn] packed GIF',name,sha(p.read_bytes()))
PATCHED={
 'AnimatedGIF.h':'5de41c4aa4ffb06a13338656fcd86d8cdc10b245a66c5fce0d4f87f3513a4864',
 'gif.inl':'af0320ed53fa15ff9ac04990371807d117653398c2bad08b2f708df8f15e55eb',
}
if 'SCons' in sys.modules:
 from SCons.Script import DefaultEnvironment
 env=DefaultEnvironment()
 run(Path(env.subst('$PROJECT_LIBDEPS_DIR'))/env.subst('$PIOENV')/'AnimatedGIF'/'src')

elif __name__=='__main__':run(Path(sys.argv[1]))
