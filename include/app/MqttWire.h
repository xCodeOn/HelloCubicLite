// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
namespace MqttWire {
// Minimal MQTT 3.1.1 QOS0 client wire codec. No heap, DHCP or broker discovery.
static constexpr size_t maxBody=384;
struct Frame {uint8_t type=0;uint16_t size=0;uint8_t body[maxBody]{};};
class Parser {
  uint8_t phase=0,bytes=0;
  uint32_t length=0,shift=0;
  uint16_t pos=0;
public:
  Frame frame{};
  void reset(){phase=0;bytes=0;length=shift=0;pos=0;}
  // 0 incomplete, 1 complete, -1 malformed/oversize (caller disconnects).
  int feed(uint8_t b){
    if(phase==0){frame.type=b;phase=1;bytes=0;length=shift=0;pos=0;return 0;}
    if(phase==1){if(++bytes>2)return -1;length|=uint32_t(b&127)<<shift;shift+=7;if(length>maxBody)return -1;if(b&128){if(bytes==2)return -1;return 0;}if(bytes>1&&!(b&127))return -1;frame.size=uint16_t(length);if(!length){reset();return 1;}phase=2;return 0;}
    frame.body[pos++]=b;if(pos==length){reset();return 1;}return 0;
  }
};
inline bool appendText(uint8_t* out,size_t cap,size_t& pos,const char* s){size_t n=strlen(s);if(n>65535||n+2>cap-pos)return false;out[pos++]=uint8_t(n>>8);out[pos++]=uint8_t(n);memcpy(out+pos,s,n);pos+=n;return true;}
inline size_t wrap(uint8_t type,uint8_t* out,size_t cap,size_t n){if(n>maxBody||cap<n+3)return 0;size_t head=n<128?2:3;memmove(out+head,out+3,n);out[0]=type;out[1]=uint8_t(n&127)|(head==3?128:0);if(head==3)out[2]=uint8_t(n>>7);return n+head;}
inline size_t connect(uint8_t* out,size_t cap,const char* id,const char* user,const char* pass){
  if(cap<13||(!*user&&*pass))return 0;size_t n=3;
  static const uint8_t hdr[]={0,4,'M','Q','T','T',4};memcpy(out+n,hdr,sizeof hdr);n+=sizeof hdr;
  out[n++]=2|(*user?128:0)|(*pass?64:0);out[n++]=0;out[n++]=30;
  if(!appendText(out,cap,n,id)||(*user&&!appendText(out,cap,n,user))||(*pass&&!appendText(out,cap,n,pass)))return 0;
  return wrap(0x10,out,cap,n-3);
}
inline size_t subscribe(uint8_t* out,size_t cap,const char* topic){if(cap<8)return 0;size_t n=3;out[n++]=0;out[n++]=1;if(!appendText(out,cap,n,topic)||n>=cap)return 0;out[n++]=0;return wrap(0x82,out,cap,n-3);}
// Only live, non-retained QoS0 publishes on a single exact command topic.
inline bool payload(const Frame& f,const char* topic,const uint8_t*& ptr,size_t& n){
  if(f.type!=0x30||f.size<2)return false;size_t len=(unsigned(f.body[0])<<8)|f.body[1];
  if(!len||len+2>f.size||len!=strlen(topic)||memcmp(f.body+2,topic,len))return false;
  ptr=f.body+len+2;n=f.size-len-2;return n>0&&n<=256;
}
}
