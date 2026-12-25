// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace SafeOta {
constexpr size_t FS_BYTES = 0x1fa000, MAX_SKETCH = 0xfeff0, MIN_SKETCH = 0x1018 + 1;
// Exact, bounded decimal and eight hex digits. No signs, whitespace or prefix accepted.
inline bool parseSize(const char* s, size_t& n) {
  n=0;if(!s||!*s)return false;
  for(;*s;++s){if(*s<'0'||*s>'9'||n>(FS_BYTES-static_cast<size_t>(*s-'0'))/10)return false;n=n*10+(*s-'0');}
  return n>0;
}
inline bool parseCRC(const char* s,uint32_t& n){
  n=0;if(!s||strlen(s)!=8)return false;
  for(;*s;++s){unsigned v;if(*s>='0'&&*s<='9')v=*s-'0';else if(*s>='a'&&*s<='f')v=*s-'a'+10;else if(*s>='A'&&*s<='F')v=*s-'A'+10;else return false;n=(n<<4)|v;}return true;
}
inline uint32_t le32(const uint8_t* b){return uint32_t(b[0])|(uint32_t(b[1])<<8)|(uint32_t(b[2])<<16)|(uint32_t(b[3])<<24);}
// ESP8266 Arduino builds require raw eboot, raw sketch at 0x1000 and a built-in length/CRC.
// This is an integrity check only, not a signature/authenticity guarantee.
class Validator {
  uint32_t crc=0xffffffff, eb=0xffffffff, expected=0;
  size_t total=0, seen=0;
  uint8_t prefix[32]{}, app[24]{};
  bool fs=false, good=false;
  static bool rawHeader(const uint8_t* h){return h[0]==0xe9 && h[1]>=1&&h[1]<=16&&h[2]==2&&h[3]==0x40;}
public:
  bool begin(bool filesystem,size_t bytes,uint32_t hash){
    *this=Validator{};fs=filesystem;total=bytes;expected=hash;
    good=fs?bytes==FS_BYTES:(bytes>=MIN_SKETCH&&bytes<=MAX_SKETCH);return good;
  }
  bool feed(const uint8_t* b,size_t n){
    if(!good||n>total-seen||(!b&&n)){good=false;return false;}
    for(size_t j=0;j<n;++j,++seen){
      const uint8_t v=b[j];
      if(seen<sizeof(prefix))prefix[seen]=v;
      if(!fs&&seen>=0x1000&&seen<0x1018)app[seen-0x1000]=v;
      crc^=v;for(unsigned i=0;i<8;i++)crc=(crc>>1)^((crc&1)?0xedb88320u:0);
      if(!fs){const uint8_t normalized=(seen>=0x1010&&seen<0x1018)?0:v;eb^=uint32_t(normalized)<<24;for(unsigned i=0;i<8;i++)eb=(eb<<1)^((eb&0x80000000u)?0x04c11db7u:0);}
    }
    if(fs&&seen>=32){good=memcmp(prefix+8,"littlefs",8)==0&&le32(prefix+24)==8192&&le32(prefix+28)==FS_BYTES/8192;}
    if(!fs&&seen>=4&&!rawHeader(prefix))good=false;
    if(!fs&&seen>=0x1018&&(!rawHeader(app)||le32(app+16)!=total))good=false;
    return good;
  }
  bool complete() const{return good&&seen==total&&(crc^0xffffffffu)==expected&&(fs||eb==le32(app+20));}
  size_t received() const{return seen;}
};
}
