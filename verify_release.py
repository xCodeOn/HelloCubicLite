#!/usr/bin/env python3
"""Offline structural validation (NOT a real hardware test) of ESP8266 4m2m images."""
import argparse, hashlib, pathlib, subprocess, struct, tempfile, shutil, json, os, sys
p=argparse.ArgumentParser(); p.add_argument('--firmware',type=pathlib.Path,required=True); p.add_argument('--fs',type=pathlib.Path,required=True); p.add_argument('--data',type=pathlib.Path,required=True);p.add_argument('--mklittlefs',type=pathlib.Path,required=True);p.add_argument('--report',type=pathlib.Path,required=True); args=p.parse_args()
checks=[]
def check(name,condition,detail=''):
 checks.append({'name':name,'pass':bool(condition),'detail':detail}); print(('PASS ' if condition else 'FAIL ')+name+' '+str(detail))
def sha(data): return hashlib.sha256(data).hexdigest()
b=args.firmware.read_bytes(); fs=args.fs.read_bytes();check('firmware bounded by 4m2m sketch slot',0x1000<len(b)<=0xfeff0,len(b));check('littlefs image exact partition length',len(fs)==0x1fa000,len(fs));check('eeprom and calibration regions not overwritten',0x200000+len(fs)==0x3fa000,'FS 0x200000–0x3fa000; EEPROM 0x3fb000')
# Arduino elf2bin stores length and eboot CRC in the first app segment after
# calculating its original XOR, so restore those eight bytes for segment checks.
img=bytearray(b); embedded_size,embedded_crc=struct.unpack_from('<II',b,0x1010); img[0x1010:0x1018]=bytes(8)
check('embedded eboot size',embedded_size==len(b),embedded_size)
def crc8266(data):
 table=[]
 for i in range(256):
  c=i<<24
  for _ in range(8): c=((c<<1)^0x04c11db7 if c&0x80000000 else c<<1)&0xffffffff
  table.append(c)
 c=0xffffffff
 for byte in data: c=((c<<8)&0xffffffff)^table[(c>>24)^byte]
 return c
check('eboot image CRC32',crc8266(img)==embedded_crc,hex(embedded_crc))
def segment_check(offset,label):
 try:
  magic,n,mode,sizefreq,entry=struct.unpack_from('<BBBBI',b,offset);check(label+' ESP image header',magic==0xe9 and 0<n<=16,{'magic':hex(magic),'segments':n,'mode':mode,'sizefreq':hex(sizefreq),'entry':hex(entry)});check(label+' DIO flash',mode==2,mode);check(label+' flash-size 4MB',sizefreq>>4==4,hex(sizefreq));
  pos=offset+8; c=0xef
  for i in range(n):
   addr,sz=struct.unpack_from('<II',b,pos); pos+=8; seg=img[pos:pos+sz]; assert len(seg)==sz; pos+=sz
   for v in seg: c^=v
  end=(pos+16)//16*16-1
  check(label+' segment XOR checksum',end<len(b) and c==b[end],hex(c))
 except Exception as e:check(label+' parse',False,str(e))
segment_check(0,'bootloader');segment_check(0x1000,'application')
with tempfile.TemporaryDirectory() as t:
 result=subprocess.run([str(args.mklittlefs.resolve()),'-u',t,'-b','8192','-p','256','-s',str(0x1fa000),str(args.fs.resolve())],capture_output=True,text=True)
 check('LittleFS extraction',result.returncode==0,result.stdout+result.stderr)
 root=pathlib.Path(t); expected={str(f.relative_to(args.data)):sha(f.read_bytes()) for f in args.data.rglob('*') if f.is_file() and '.git' not in f.parts and f.name!='.DS_Store'}; actual={str(f.relative_to(root)):sha(f.read_bytes()) for f in root.rglob('*') if f.is_file()};
 check('LittleFS byte-for-byte data files',actual==expected,{'expected':len(expected),'actual':len(actual),'missing':sorted(set(expected)-set(actual)),'extra':sorted(set(actual)-set(expected)),'changed':sorted(k for k in set(expected)&set(actual) if expected[k]!=actual[k])});check('web index present','web/index.html' in actual); 
 config=root/'config.json'
 if config.is_file():
  try:
   conf=json.loads(config.read_text());check('factory Wi-Fi credentials excluded',not conf.get('wifi_ssid') and not conf.get('wifi_password'))
  except Exception as e:check('factory config parse',False,str(e))
summary={'firmware':{'name':args.firmware.name,'bytes':len(b),'sha256':sha(b)},'filesystem':{'name':args.fs.name,'bytes':len(fs),'sha256':sha(fs),'flash_offset':'0x200000'},'checks':checks,'pass':sum(c['pass'] for c in checks),'fail':sum(not c['pass'] for c in checks),'hardware_tested':False};args.report.write_text(json.dumps(summary,indent=2));sys.exit(1 if summary['fail'] else 0)
