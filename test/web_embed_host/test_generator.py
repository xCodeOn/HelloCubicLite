#!/usr/bin/env python3
"""Check embedded WASM MIME, exact gzip bytes, deterministic output and caps.
Synthetic fixtures, no physical device or network required.
"""
from pathlib import Path
import tempfile,importlib.util,random,gzip,hashlib,re
root=Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location('generator',root/'scripts/generate_web_assets.py')
g=importlib.util.module_from_spec(spec);spec.loader.exec_module(g)
def reject(name,task):
 try:task()
 except ValueError as e:print('PASS '+name+': '+str(e))
 else:raise AssertionError(name)
with tempfile.TemporaryDirectory() as td:
 d=Path(td);web=d/'web';(web/'css').mkdir(parents=True);(web/'js').mkdir()
 for name,content in [('index.html',b'<html/>'),('css/style.css',b'body{}'),('js/app.js',b'void 0;')]:
  (web/name).write_bytes(content)
 # Valid WebAssembly magic and embedded NUL test; route response is binary-safe.
 wasm=b'\0asm\x01\0\0\0'+bytes(range(256))*1024
 (web/'js/clockface-preview.wasm').write_bytes(wasm)
 hdr=d/'assets.h';manifest=d/'manifest.json'
 m=g.generate(web,hdr,manifest);w=next(x for x in m['files'] if x['path'].endswith('.wasm'))
 assert w['mime']=='application/wasm' and w['raw_bytes']==len(wasm)
 print('PASS WASM MIME and raw byte length')
 text=hdr.read_text();arr=re.search(r'\b'+w['symbol']+r'\[\] PROGMEM = \{(.*?)\};',text,re.S)
 b=bytes(int(x,16) for x in re.findall(r'0x([0-9a-f]{2})',arr.group(1)))
 assert gzip.decompress(b)==wasm and hashlib.sha256(b).hexdigest()==w['gzip_sha256']
 print('PASS binary gzip exact bytes, independent decompression and SHA256')
 first=(hdr.read_bytes(),manifest.read_bytes());g.generate(web,hdr,manifest)
 assert (hdr.read_bytes(),manifest.read_bytes())==first
 print('PASS deterministic repeated generation')
 (web/'js/clockface-preview.wasm').write_bytes(b'0'*(g.MAX_ASSET_RAW+1))
 reject('single raw asset cap',lambda:g.generate(web,hdr,manifest))
 r=random.Random(12345);(web/'js/clockface-preview.wasm').write_bytes(r.randbytes(g.MAX_ASSET_GZIP+1024))
 reject('single gzip asset cap',lambda:g.generate(web,hdr,manifest))
 (web/'js/clockface-preview.wasm').write_bytes(r.randbytes(90*1024))
 (web/'js/second.wasm').write_bytes(r.randbytes(80*1024))
 reject('combined gzip cap',lambda:g.generate(web,hdr,manifest))
print('6 PASS / 0 FAIL')
