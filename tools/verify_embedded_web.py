#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Verify generated gzip, host Webserver response bytes and (optionally) exact ESP ELF.
No network/device access. This does not claim physical HTTP or flash testing.
"""
import argparse,gzip,hashlib,json,pathlib,re,subprocess,sys
p=argparse.ArgumentParser();p.add_argument('--web',required=True,type=pathlib.Path);p.add_argument('--header',required=True,type=pathlib.Path);p.add_argument('--manifest',required=True,type=pathlib.Path);p.add_argument('--http',required=True,type=pathlib.Path);p.add_argument('--elf',type=pathlib.Path);p.add_argument('--nm',type=pathlib.Path);p.add_argument('--objdump',type=pathlib.Path);p.add_argument('--report',required=True,type=pathlib.Path);a=p.parse_args()
checks=[]
def sha(b):return hashlib.sha256(b).hexdigest()
def check(n,ok,details=''):
    checks.append({'name':n,'pass':bool(ok),'details':details});print(('PASS ' if ok else 'FAIL ')+n)
m=json.loads(a.manifest.read_text());header=a.header.read_text();arrays={s:bytes(int(x,16) for x in re.findall(r'0x[0-9a-f]{2}',data)) for s,data in re.findall(r'\b(web_asset_\d+)\[\] PROGMEM = \{([^}]+)\};',header)}
source_paths={str(f.relative_to(a.web).as_posix()) for f in a.web.rglob('*') if f.is_file() and f.name!='xcodeon.marker'}
expected_paths={r['path'][1:] for r in m['files']};check('asset manifest covers exact web sources excluding internal marker',source_paths==expected_paths,{'count':len(expected_paths)})
check('generated PROGMEM array symbols exactly match manifest',set(arrays)=={r['symbol'] for r in m['files']})
http_paths={str(f.relative_to(a.http).as_posix())[:-3] for f in a.http.rglob('*.gz') if f.is_file()};check('host actual route response list exactly matches sources',http_paths==expected_paths)
elf_bytes=None;symbols={};sections=[]
if a.elf:
    assert a.nm and a.objdump,'ELF requires exact Xtensa nm and objdump paths'
    elf_bytes=a.elf.read_bytes()
    nm=subprocess.check_output([str(a.nm),'-S','--defined-only',str(a.elf)],text=True)
    for line in nm.splitlines():
        match=re.match(r'\s*([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+\w\s+(.*)',line)
        if not match:continue
        symbol=re.search(r'web_asset_\d+',match[3]);
        if symbol:symbols.setdefault(symbol.group(),[]).append((int(match[1],16),int(match[2],16)))
    objdump=subprocess.check_output([str(a.objdump),'-h',str(a.elf)],text=True)
    for line in objdump.splitlines():
        match=re.match(r'\s*\d+\s+(\S+)\s+([\da-fA-F]+)\s+([\da-fA-F]+)\s+([\da-fA-F]+)\s+([\da-fA-F]+)',line)
        if match:sections.append((match[1],int(match[2],16),int(match[3],16),int(match[5],16)))
    check('linked ELF contains exactly one symbol per embedded asset',set(symbols)==set(arrays) and all(len(v)==1 for v in symbols.values()),{'symbol_count':sum(len(v) for v in symbols.values())})
records=[]
for r in m['files']:
    path=r['path'];raw=(a.web/path[1:]).read_bytes();packed=arrays.get(r['symbol'],b'');http=(a.http/(path[1:]+'.gz')).read_bytes()
    try:decomp=gzip.decompress(packed)
    except Exception:decomp=None
    check(path+' raw/gzip/header exact SHA256 and length',len(raw)==r['raw_bytes'] and sha(raw)==r['raw_sha256'] and len(packed)==r['gzip_bytes'] and sha(packed)==r['gzip_sha256'] and decomp==raw)
    check(path+' actual host response bytes byte-identical',http==packed)
    rec=dict(r)
    if elf_bytes is not None:
        locations=symbols.get(r['symbol'],[]);ok=False
        if len(locations)==1:
            addr,size=locations[0]
            for name,sectsize,vma,off in sections:
                if vma<=addr and addr+size<=vma+sectsize:
                    linked=elf_bytes[off+addr-vma:off+addr-vma+size]
                    ok=(0x40200000<=addr<0x40600000 and name=='.irom0.text' and size==len(packed) and linked==packed)
                    rec.update(address=hex(addr),section=name,elf_bytes=size,elf_sha256=sha(linked));break
        check(path+' exact linked payload in flash .irom0.text',ok)
    records.append(rec)
summary={'web_manifest_sha256':sha(a.manifest.read_bytes()),'assets':records,'file_count':len(records),'total_raw_bytes':sum(r['raw_bytes'] for r in records),'total_gzip_bytes':sum(r['gzip_bytes'] for r in records),'elf_sha256':sha(elf_bytes) if elf_bytes else None,'checks':checks,'pass':sum(c['pass'] for c in checks),'fail':sum(not c['pass'] for c in checks),'hardware_tested':False}
a.report.write_text(json.dumps(summary,indent=2,ensure_ascii=False)+'\n');print(f'{summary["pass"]} PASS / {summary["fail"]} FAIL');sys.exit(1 if summary['fail'] else 0)
