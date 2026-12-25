// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace WeatherWire {
// Fixed caps for the small JSON forecast endpoints. No per-byte timeout
// renewal; a peer dripping one byte at a time cannot hold the display forever.
constexpr uint32_t dnsMs=2000,tcpMs=2500,tlsMs=10000,httpMs=6000;
constexpr size_t maxHeader=2048,maxLine=384,maxBody=16384;
inline bool elapsed(uint32_t now,uint32_t since,uint32_t duration){return uint32_t(now-since)>=duration;}
inline bool due(uint32_t now,uint32_t at){return int32_t(now-at)>=0;}
inline uint32_t retryDelay(uint8_t failures,bool pressure){
  if(pressure)return 30000u;
  const unsigned n=failures>4?4:failures;
  return 120000u<<n; // 2,4,8,16,32 min, bounded
}
// Exact pinned Xtensa heap measurements: StackThunk=6200; SSL context
// make_shared=3424; minimal X509 make_shared=3080; TLS record overhead
// RX+325 and TX=512+85. TLS subtotal=recv+13626, excluding network
// pbuf/TCP, control blocks, selected trust anchor and application state.
// Budget each phase independently because TCP allocates before handshake.
constexpr uint32_t tlsFixed=13626,thunkBytes=6200;
constexpr uint32_t beforeReserve=5500,afterReserve=4200;
inline unsigned bufferSize(uint32_t heap,uint32_t largest,bool thunkAllocated=false){
  const uint32_t fixed=tlsFixed-(thunkAllocated?thunkBytes:0);
  const uint32_t reserve=thunkAllocated?afterReserve:beforeReserve;
  const uint32_t minBlock=thunkAllocated?4500:6500;
  if(heap>=fixed+16384+reserve&&largest>=17500)return 16384;
  if(heap>=fixed+8192+reserve&&largest>=9000)return 8192;
  if(heap>=fixed+4096+reserve&&largest>=minBlock)return 4096;
  return 0;
}
// With the core's shared IRAM second heap the record payloads must be
// allocated there, never silently fall back to DRAM. The fixed DRAM cost
// remains thunk 6200, client 3424, X509 3080; retain the full old reserves.
constexpr uint32_t iramDramFixed=12704;
constexpr uint32_t iramOverhead=325+512+85;
// Also reserve space for two shared_ptr control blocks and UMM metadata.
constexpr uint32_t iramReserve=768;
inline unsigned splitBufferSize(uint32_t heap,uint32_t largest,uint32_t iram,uint32_t iramLargest,bool thunkAllocated=false){
  const uint32_t fixed=iramDramFixed-(thunkAllocated?thunkBytes:0);
  const uint32_t reserve=thunkAllocated?afterReserve:beforeReserve;
  if(heap<fixed+reserve||largest<(thunkAllocated?4500u:6500u))return 0;
  for(unsigned recv=16384;recv>=4096;recv/=2){
    if(iram>=recv+iramOverhead+iramReserve&&iramLargest>=recv+325+128)return recv;
  }
  return 0;
}
inline bool equals(const char* a,const char* b){
  while(*a&&*b){char x=*a++,y=*b++;if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return false;}return *a==*b;
}
struct Response { int status=0; int32_t length=-1; bool chunked=false; };
template<class Reader>
bool headers(Reader& stream,Response& result,char* line){
  result=Response{};size_t total=0;bool first=true;
  if(!line)return false;
  while(total<maxHeader){
    size_t n=0;int b=-1;
    while(total<maxHeader&&(b=stream.read())>=0){++total;if(b=='\n')break;if(n>=maxLine||b==0)return false;line[n++]=char(b);}
    if(b!='\n'||!n||line[n-1]!='\r')return false;
    line[--n]=0;
    if(first){
      if(n<12||strncmp(line,"HTTP/1.",7)||(line[7]!='0'&&line[7]!='1')||line[8]!=' '||
         line[9]<'1'||line[9]>'5'||line[10]<'0'||line[10]>'9'||line[11]<'0'||line[11]>'9')return false;
      result.status=(line[9]-'0')*100+(line[10]-'0')*10+line[11]-'0';first=false;continue;
    }
    if(!n)return !(result.chunked&&result.length>=0);
    char* colon=strchr(line,':');if(!colon)return false;*colon++=0;
    while(*colon==' '||*colon=='\t')++colon;
    char* end=colon+strlen(colon);while(end>colon&&(end[-1]==' '||end[-1]=='\t'))*--end=0;
    if(equals(line,"Content-Length")){
      if(!*colon)return false;uint32_t size=0;
      for(const char* p=colon;*p;++p){if(*p<'0'||*p>'9')return false;size=size*10+unsigned(*p-'0');if(size>maxBody)return false;}
      if(result.length>=0&&uint32_t(result.length)!=size)return false;result.length=size;
    }else if(equals(line,"Transfer-Encoding")){if(equals(colon,"chunked")&&!result.chunked)result.chunked=true;else if(!equals(colon,"identity"))return false;}
    else if(equals(line,"Content-Encoding")&&!equals(colon,"identity"))return false;
  }
  return false;
}
template<class Client,class Clock>
class Reader {
  Client& client;Clock& clock;uint32_t start;size_t left=maxHeader+maxBody+4096,bodyLeft=0,chunkLeft=0;
  bool timedOut=false,tooLong=false,bodyMode=false,chunked=false,knownLength=false,afterChunk=false,done=false,malformed=false;
  int raw(){
    if(!left){tooLong=true;return -1;}
    while(!elapsed(clock.now(),start,httpMs)&&clock.online()){
      if(client.available()){int value=client.read();if(value>=0){--left;return value;}}
      if(!client.connected())return -1;
      clock.idle();
    }
    timedOut=true;return -1;
  }
  bool crlf(){return raw()=='\r'&&raw()=='\n';}
  bool nextChunk(){
    if(afterChunk&&!crlf())return false;
    size_t number=0;unsigned digits=0;
    for(;;){
      int c=raw();if(c=='\r')break;
      int h=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;
      if(h<0||++digits>5)return false;number=number*16+unsigned(h);if(number>bodyLeft)return false;
    }
    if(!digits||raw()!='\n')return false;
    chunkLeft=number;
    if(!number){
      // A server can append optional trailers; consume bounded CRLF lines
      // without retaining them. Never treat trailer bytes as JSON.
      unsigned count=0,line=0;int previous=0;
      while(count++<maxLine){int b=raw();if(b<0)return false;if(b=='\n'){if(previous!='\r')return false;if(line==1){done=true;return true;}line=0;}else ++line;previous=b;}
      return false;
    }
    afterChunk=true;return true;
  }
public:
  Reader(Client& c,Clock& t):client(c),clock(t),start(t.now()){}
  void beginBody(int32_t length,bool chunks=false){bodyMode=true;chunked=chunks;knownLength=length>=0;bodyLeft=length>=0?size_t(length):maxBody;}
  int read(){
    if(!bodyMode)return raw();
    if(done)return -1;
    if(chunked&&!chunkLeft){if(!nextChunk()){malformed=true;return -1;}if(done)return -1;}
    if(!bodyLeft){tooLong=true;return -1;}
    int b=raw();if(b>=0){--bodyLeft;if(chunked)--chunkLeft;}return b;
  }
  size_t readBytes(char* dst,size_t count){size_t n=0;while(n<count){int b=read();if(b<0)break;dst[n++]=char(b);}return n;}
  bool failed()const{return timedOut||tooLong||malformed;}
  bool finish(){
    if(failed())return false;
    if(knownLength&&!bodyLeft)return true;
    while(true){
      int b=read();if(b<0)break;
      if(b!=' '&&b!='\t'&&b!='\r'&&b!='\n')return false;
      if(knownLength&&!bodyLeft)return !failed();
    }
    return !failed()&&(chunked?done:(!knownLength||bodyLeft==0));
  }
};
}
