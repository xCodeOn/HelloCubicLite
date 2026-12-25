"""Disable unused SD/SPIFFS access in the exact pinned TJpg_Decoder 1.1.0.
The firmware uses explicit LittleFS calls and has no SD hardware/API. Decoder
algorithm/workspace size, filesystem File overloads and all image output unchanged.
Allocate the unchanged work pool only during JPEG operations on ESP8266;
allocation failure returns JDR_MEM1 and RAII frees it on every exit.
"""
from pathlib import Path
import hashlib,re
from SCons.Script import DefaultEnvironment
env=DefaultEnvironment()
libroot=Path(env.subst('$PROJECT_LIBDEPS_DIR'))/env.subst('$PIOENV')/'TJpg_Decoder'/'src'
sha=lambda b:hashlib.sha256(b).hexdigest()
# One conditional macro and four default arguments only (the app already passes LittleFS).
MARKER='XCODEON_TJPG_DEFAULT_FS'
anchor='  #include "tjpgd.h"'
define='''
  // xCodeOn ESP8266 has only LittleFS; do not retain the unused SPIFFS global.
  #if defined(ARDUINO_ARCH_ESP8266)
    #define XCODEON_TJPG_DEFAULT_FS LittleFS
  #else
    #define XCODEON_TJPG_DEFAULT_FS SPIFFS
  #endif'''
sdold='#define TJPGD_LOAD_SD_LIBRARY'
sdnew='''#if !defined(ARDUINO_ARCH_ESP8266)
#define TJPGD_LOAD_SD_LIBRARY
#endif // xCodeOn: no unused SD transport on ESP8266'''
def patch_header(s):
 assert s.count(anchor)==1 and s.count('fs = SPIFFS')==4
 return s.replace(anchor,anchor+define).replace('fs = SPIFFS','fs = XCODEON_TJPG_DEFAULT_FS')
def reverse_header(s):return s.replace(define,'').replace('fs = XCODEON_TJPG_DEFAULT_FS','fs = SPIFFS')
def patch_config(s):
 assert s.count(sdold)==1
 return s.replace(sdold,sdnew)
def reverse_config(s):return s.replace(sdnew,sdold)
old_h='  uint8_t workspace[TJPGD_WORKSPACE_SIZE] __attribute__((aligned(4)));'
new_h='''#if !defined(ARDUINO_ARCH_ESP8266)
'''+old_h+'''
#endif // xCodeOn lazy JPEG workspace'''
old_cpp='#include "TJpg_Decoder.h"'
new_cpp=old_cpp+'''
#if defined(ARDUINO_ARCH_ESP8266)
#include <stdlib.h>
namespace {
class XCodeOnJpegWorkspace {
  uint8_t* pool;
 public:
  XCodeOnJpegWorkspace():pool(static_cast<uint8_t*>(malloc(TJPGD_WORKSPACE_SIZE))){}
  ~XCodeOnJpegWorkspace(){free(pool);}
  XCodeOnJpegWorkspace(const XCodeOnJpegWorkspace&)=delete;
  XCodeOnJpegWorkspace& operator=(const XCodeOnJpegWorkspace&)=delete;
  uint8_t* get()const{return pool;}
};
}
#endif'''
def lazy_header(s):
 assert s.count(old_h)==1
 return s.replace(old_h,new_h)
def reverse_lazy_header(s):return s.replace(new_h,old_h)
def lazy_cpp(s):
 assert s.count(old_cpp)==1
 s=s.replace(old_cpp,new_cpp)
 def repl(m):
  call=m.group(0)
  return '#if defined(ARDUINO_ARCH_ESP8266)\n  XCodeOnJpegWorkspace temporaryPool;\n  '+call.replace('jresult = jd_prepare','jresult = temporaryPool.get() ? jd_prepare').replace(', workspace,',', temporaryPool.get(),').removesuffix(';')+' : JDR_MEM1;\n#else\n  '+call+'\n#endif // xCodeOn lazy JPEG workspace'
 s,n=re.subn(r'jresult = jd_prepare\(&jdec, jd_input, workspace, TJPGD_WORKSPACE_SIZE, (?:\(unsigned int\))?0\);',repl,s)
 assert n==6
 return s
def reverse_lazy_cpp(s):
 s=s.replace(new_cpp,old_cpp)
 s,n=re.subn(r'#if defined\(ARDUINO_ARCH_ESP8266\)\n  XCodeOnJpegWorkspace temporaryPool;\n  jresult = temporaryPool.get\(\).*?\n#else\n  (jresult = jd_prepare\(&jdec, jd_input, workspace, TJPGD_WORKSPACE_SIZE, (?:\(unsigned int\))?0\);)\n#endif // xCodeOn lazy JPEG workspace',r'\1',s,flags=re.S)
 assert n==6
 return s

def combined_header(s):return lazy_header(patch_header(s))
def reverse_combined_header(s):return reverse_header(reverse_lazy_header(s))
def apply(name,expected,marker,fn,reverse):
 p=libroot/name;raw=p.read_bytes();s=raw.decode('utf-8')
 if marker in s:
  recovered=reverse(s)
  assert sha(recovered.encode())==expected,'Patched source mismatch: '+name
  transformed=fn(recovered)
  if transformed!=s:
   # Exact previously-qualified LittleFS-only build dependency may exist in cache.
   assert name=='TJpg_Decoder.h' and sha(raw)=='078c65a4549d8f6dacb66ae79d306fe9996ad7cdf1a15e4469001bd14869ef1e','Unexpected partial patch: '+name
   p.write_bytes(transformed.encode('utf-8'))
  return
 assert sha(raw)==expected,'Unexpected TJpg_Decoder 1.1.0 source: '+name
 p.write_bytes(fn(s).encode('utf-8'))
apply('TJpg_Decoder.h','546b837486eca6bd7a8d901ae39620ae0cd78c7f4c26129464b1ee948f2d45cf',MARKER,combined_header,reverse_combined_header)
apply('User_Config.h','8ea856a38789816bbce70ab0f6bbd3fc26e0742f4bc4f3f7c0723daac4be4133','xCodeOn: no unused SD',patch_config,reverse_config)
apply('TJpg_Decoder.cpp','9fc483e9c0ab9a13ce5621dd9d3eda27157a59baff62a19da44cada1943918c6','XCodeOnJpegWorkspace',lazy_cpp,reverse_lazy_cpp)
print('[xCodeOn] Verified/patched pinned TJpg_Decoder 1.1.0: LittleFS only, lazy JPEG pool for ESP8266')
