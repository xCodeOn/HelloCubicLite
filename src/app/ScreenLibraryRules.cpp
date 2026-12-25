// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/ScreenLibrary.h"
namespace {
constexpr size_t crcOffset=38;
uint32_t crc32(const uint8_t* data,size_t n){uint32_t crc=0xFFFFFFFFu;for(size_t i=0;i<n;++i){crc^=data[i];for(int bit=0;bit<8;++bit)crc=(crc>>1)^(crc&1?0xEDB88320u:0u);}return ~crc;}
}
namespace ScreenLibrary {
bool encode(const WidgetLayout& layout,uint8_t* out,size_t size){
    // Explicit, stable wire format: 4-byte magic, one version byte, four
    // widget IDs, 25-byte title, four packed rectangles, CRC32 little-endian.
    if(!out||size!=encodedSize||!layout.valid()||!layout.title[0])return false;
    out[0]='X';out[1]='C';out[2]='S';out[3]='L';out[4]=1;
    for(size_t i=0;i<4;i++)out[5+i]=static_cast<uint8_t>(layout.slots[i]);
    memcpy(out+9,layout.title,sizeof layout.title);memcpy(out+34,layout.geometry,4);
    uint32_t crc=crc32(out,crcOffset);for(size_t i=0;i<4;i++)out[crcOffset+i]=uint8_t(crc>>(i*8));return true;
}
bool decode(const uint8_t* data,size_t size,WidgetLayout& layout){
    if(!data||size!=encodedSize||data[0]!='X'||data[1]!='C'||data[2]!='S'||data[3]!='L'||data[4]!=1)return false;
    uint32_t expected=0;for(size_t i=0;i<4;i++)expected|=uint32_t(data[crcOffset+i])<<(i*8);if(expected!=crc32(data,crcOffset))return false;
    WidgetLayout candidate;for(size_t i=0;i<4;i++)candidate.slots[i]=static_cast<WidgetKind>(data[5+i]);
    memcpy(candidate.title,data+9,sizeof candidate.title);memcpy(candidate.geometry,data+34,4);
    if(!candidate.valid()||!candidate.title[0])return false;layout=candidate;return true;
}
}
