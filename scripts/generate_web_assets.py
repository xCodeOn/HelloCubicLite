#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Deterministic gzip payloads for the xCodeOn ESP8266 web panel.

The web directory is the sole source of truth; no old build or Internet dependency.
Only explicit allowed static extensions, no symlinks, hidden paths or marker file.
"""
from pathlib import Path
import argparse, gzip, hashlib, io, json, re

MIME={'.html':'text/html; charset=utf-8','.htm':'text/html; charset=utf-8',
      '.css':'text/css; charset=utf-8','.js':'application/javascript; charset=utf-8',
      '.json':'application/json; charset=utf-8','.wasm':'application/wasm','.svg':'image/svg+xml',
      '.png':'image/png','.jpg':'image/jpeg','.jpeg':'image/jpeg','.webp':'image/webp',
      '.gif':'image/gif','.ico':'image/x-icon','.woff2':'font/woff2','.woff':'font/woff',
      '.txt':'text/plain; charset=utf-8'}
MAX_BYTES=160*1024 # combined embedded gzip ceiling; linker enforces sketch size separately
MAX_ASSET_RAW=512*1024 # reject accidentally bundled huge single file
MAX_ASSET_GZIP=112*1024 # bounded individual asset even if combined cap permits more

def gzip_bytes(data):
    buf=io.BytesIO()
    # filename empty, mtime zero and portable OS field; same bytes across clean builds.
    with gzip.GzipFile(filename='',mode='wb',fileobj=buf,compresslevel=9,mtime=0) as writer:
        writer.write(data)
    return buf.getvalue()

def sha(data): return hashlib.sha256(data).hexdigest()

def write_if_changed(p,data):
    p.parent.mkdir(parents=True,exist_ok=True)
    if p.exists() and p.read_bytes()==data:return False
    tmp=p.with_suffix(p.suffix+'.tmp');tmp.write_bytes(data);tmp.replace(p);return True

def generate(root,output,manifest):
    root=Path(root);output=Path(output);manifest=Path(manifest)
    if not root.is_dir():raise ValueError(f'No web asset root: {root}')
    records=[]; arrays=[]; rows=[]
    for p in sorted(root.rglob('*')):
        rel=p.relative_to(root).as_posix()
        if p.is_symlink():raise ValueError(f'Symlink in web sources: {rel}')
        if p.is_dir():continue
        if not p.is_file():raise ValueError(f'Unsupported web entry: {rel}')
        if rel=='xcodeon.marker': continue # marker belongs to FS schema, not exposed UI
        if not re.fullmatch(r'[A-Za-z0-9._/-]+',rel) or any(x.startswith('.') for x in rel.split('/')):
            raise ValueError(f'Unexpected path in web assets: {rel}')
        mime=MIME.get(p.suffix.lower());
        if not mime:raise ValueError(f'Unexpected file type in web assets: {rel}')
        if p.stat().st_size>MAX_ASSET_RAW:raise ValueError(f'Embedded asset {rel} raw size exceeds {MAX_ASSET_RAW}')
        raw=p.read_bytes();packed=gzip_bytes(raw)
        if len(packed)>MAX_ASSET_GZIP:raise ValueError(f'Embedded asset {rel} gzip size exceeds {MAX_ASSET_GZIP}')
        if not raw:raise ValueError(f'Empty web asset: {rel}')
        assert gzip.decompress(packed)==raw
        i=len(records);name=f'web_asset_{i:03d}'
        records.append({'path':'/'+rel,'mime':mime,'raw_bytes':len(raw),'raw_sha256':sha(raw),'gzip_bytes':len(packed),'gzip_sha256':sha(packed),'symbol':name})
        lines=['    '+','.join(f'0x{x:02x}' for x in packed[j:j+20])+',' for j in range(0,len(packed),20)]
        arrays.append(f'alignas(4) static const uint8_t {name}[] PROGMEM = {{\n'+'\n'.join(lines)+'\n};')
        rows.append(f'    {{"/{rel}", "{mime}", {name}, sizeof({name})}},')
    paths={r['path'] for r in records}; required={'/index.html','/css/style.css','/js/app.js'}
    if not required<=paths:raise ValueError(f'Missing required web assets: {required-paths}')
    nbytes=sum(r['gzip_bytes'] for r in records)
    if nbytes>MAX_BYTES:raise ValueError(f'Embedded gzip payload {nbytes} > {MAX_BYTES}')
    header='''// AUTO-GENERATED from data/web by scripts/generate_web_assets.py; do not edit.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
namespace EmbeddedWeb {
struct Asset {const char* path;const char* mime;const uint8_t* bytes;size_t length;};
'''+ '\n\n'.join(arrays)+'\n\nstatic const Asset assets[] = {\n'+'\n'.join(rows)+'''\n};
inline const Asset* find(const char* path){
    if(!path)return nullptr;
    for(const auto& item:assets)if(strcmp(item.path,path)==0)return &item;
    return nullptr;
}
}
'''
    manifest_data={'schema':'xCodeOn embedded web assets 1','files':records,'file_count':len(records),'raw_bytes':sum(r['raw_bytes'] for r in records),'gzip_bytes':nbytes}
    write_if_changed(output,header.encode('utf-8'));write_if_changed(manifest,(json.dumps(manifest_data,indent=2,ensure_ascii=False)+'\n').encode('utf-8'))
    print(f'[xCodeOn] Embedded {len(records)} web assets ({manifest_data["raw_bytes"]} raw / {nbytes} gzip bytes)')
    return manifest_data

def main():
    p=argparse.ArgumentParser();p.add_argument('--web',required=True,type=Path);p.add_argument('--output',required=True,type=Path);p.add_argument('--manifest',required=True,type=Path);a=p.parse_args();generate(a.web,a.output,a.manifest)
if __name__=='__main__':main()
