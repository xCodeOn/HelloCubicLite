// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
namespace BootFilesystem {
enum class State:uint8_t { Ready, KnownLegacy, StorageUnavailable, InterruptedWrite, MountFailed, UnknownSchema };
inline bool usable(State s){return s==State::Ready||s==State::KnownLegacy;}
// All web assets and weather CA anchors are in the firmware. Only the data
// schema marker is required, not the obsolete copies of HTML/CSS/JS/certs.
// A missing marker can be recognized by exact released legacy index bytes
// (size + CRC32). Never accept an existing malformed marker or pending OTA.
template<class FS> State schema(FS& fs){
    const char* path="/web/xcodeon.marker";
    if(fs.exists(path)){
        auto file=fs.open(path,"r");
        constexpr char marker[]="xCodeOn web schema 2\n";
        if(!file||file.size()!=sizeof(marker)-1)return State::UnknownSchema;
        for(size_t i=0;i<sizeof(marker)-1;++i)if(file.read()!=marker[i])return State::UnknownSchema;
        return State::Ready;
    }
    auto index=fs.open("/web/index.html","r");
    if(!index||(index.size()!=3557&&index.size()!=3562))return State::UnknownSchema;
    const size_t length=index.size();
    uint32_t crc=0xffffffffu;
    for(size_t i=0;i<length;++i){const int b=index.read();if(b<0)return State::UnknownSchema;
        crc^=uint8_t(b);for(unsigned j=0;j<8;++j)crc=(crc>>1)^((crc&1)?0xedb88320u:0);}
    crc=~crc;
    return ((length==3557&&(crc==0xbe2650cau||crc==0xb69a5203u))||(length==3562&&crc==0xa62e179cu))?State::KnownLegacy:State::UnknownSchema; // v1.1.8–1.1.10
}
template<class FS,class Wait> State evaluate(bool secureReady,bool pending,FS& fs,Wait wait){
    if(!secureReady)return State::StorageUnavailable;
    if(pending)return State::InterruptedWrite;
    bool mounted=false;
    for(unsigned i=0;i<3;++i){if(fs.begin()){mounted=true;break;}if(i!=2)wait();}
    if(!mounted)return State::MountFailed;
    const auto first=schema(fs);
    if(usable(first))return first;
    wait();return schema(fs); // retry transient file read; never format or write
}
}
