// SPDX-License-Identifier: GPL-3.0-or-later
#include "display/MediaRuntimePolicy.h"
#include "display/MediaTransfer.h"
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <random>
#include <vector>
#include <cstring>
using MediaTransfer::Result;
static int ok=0,bad=0;
static void check(bool v,const char* why){if(v)++ok;else{++bad;std::cerr<<"FAIL "<<why<<"\n";}}
struct Clock{
    uint32_t t=0,yields=0;
    uint32_t now()const{return t;}
    void yield(){++t;++yields;}
};
struct Reader{
    std::vector<uint8_t> v;
    size_t pos=0,limit=512,readCalls=0,maxRequest=0;
    size_t failAt=SIZE_MAX;
    bool impossible=false;
    size_t read(uint8_t* d,size_t n){
        ++readCalls;maxRequest=std::max(maxRequest,n);
        if(impossible)return n+1;
        if(pos>=failAt)return 0;
        const size_t count=std::min({n,limit,v.size()-pos,failAt-pos});
        memcpy(d,v.data()+pos,count);pos+=count;return count;
    }
};
struct Writer{
    std::vector<uint8_t> v;
    Clock& clock;
    size_t maxWrite=512,disconnectAt=SIZE_MAX,stallAt=SIZE_MAX,writeCalls=0,maxRequest=0;
    uint32_t writeDelay=0;
    bool impossible=false;
    explicit Writer(Clock& c):clock(c){}
    bool connected()const{return v.size()<disconnectAt;}
    size_t write(const uint8_t* d,size_t n){
        ++writeCalls;maxRequest=std::max(maxRequest,n);clock.t+=writeDelay;
        if(impossible)return n+1;
        if(v.size()>=stallAt)return 0;
        const size_t count=std::min({n,maxWrite,disconnectAt-v.size(),stallAt-v.size()});
        v.insert(v.end(),d,d+count);return count;
    }
};
static std::vector<uint8_t> payload(size_t n){
    std::vector<uint8_t> v(n);uint32_t x=42;
    for(auto& c:v){x=x*1664525u+1013904223u;c=uint8_t(x>>24);}
    return v;
}
int main(){
    using namespace MediaRuntime;
    check(allowGif(32000,25000,24132),"available reserve and contiguous block");
    check(!allowGif(26000,25000,24132),"reject insufficient network reserve");
    check(!allowGif(60000,24000,24132),"reject fragmented heap");
    check(!allowGif(128,128,24132),"avoid size underflow");
    check(!emergencyNetworkPressure(3500)&&emergencyNetworkPressure(3499)&&!emergencyNetworkPressure(7000),"emergency gate only, brief polls retain GIF");
    check(!bulkTransfer(16000,8000)&&bulkTransfer(16385,15000)&&bulkTransfer(512,7999),"only large or low-heap file transfers suspend");
    Retry retry;TransferGate gate;
    const uint32_t nearWrap=0xfffffff0u;
    check(retry.ready(nearWrap)&&gate.ready(nearWrap),"initial gates ready");
    retry.failure(nearWrap,false);
    check(!retry.ready(nearWrap+FailureGapMs-1)&&retry.ready(nearWrap+FailureGapMs),"single candidate wrap-safe gap");
    retry.failure(nearWrap,true);
    check(!retry.ready(nearWrap+CycleRetryMs-1)&&retry.ready(nearWrap+CycleRetryMs),"cycle wrap-safe backoff");
    // Readiness clears the elapsed timer so 25 days later can't resurrect it.
    check(retry.ready(nearWrap+0x80000000u),"elapsed retry remains ready");
    gate.extend(nearWrap);check(!gate.ready(nearWrap+249)&&gate.ready(nearWrap+250),"quiet window crosses wrap");
    gate.extend(500);gate.extend(600);check(!gate.ready(849)&&gate.ready(850),"new transfers extend quiet window");
    check(gate.ready(850u+0x80000000u),"elapsed quiet gate remains ready");
    // Full maximum upload-size download, exact bytes and bounded transfer buffer.
    Clock c1;Reader r1{payload(1800000)};Writer w1(c1);w1.maxWrite=137;
    check(MediaTransfer::run(r1,w1,c1,r1.v.size())==Result::Complete,"max media download with partial socket writes");
    check(w1.v==r1.v,"download exact bytes");
    check(r1.maxRequest<=MediaTransfer::ChunkBytes&&w1.maxRequest<=MediaTransfer::ChunkBytes,"bounded fixed buffer");
    check(c1.yields==w1.writeCalls&&c1.yields>3000,"yield after each bounded write");
    Clock c2;c2.t=nearWrap;Reader r2{payload(76543)};r2.limit=79;Writer w2(c2);w2.maxWrite=41;
    check(MediaTransfer::run(r2,w2,c2,r2.v.size())==Result::Complete&&w2.v==r2.v,"partial file and socket reads/writes across wrap");
    Clock c3;Reader r3{payload(8192)};Writer w3(c3);w3.disconnectAt=777;
    check(MediaTransfer::run(r3,w3,c3,r3.v.size())==Result::Disconnected&&w3.v.size()==777,"client disconnect after partial Content-Length");
    Clock c4;c4.t=nearWrap;Reader r4{payload(16384)};Writer w4(c4);w4.stallAt=1024;
    check(MediaTransfer::run(r4,w4,c4,r4.v.size())==Result::TimedOut&&w4.v.size()==1024,"no-progress socket deadline");
    check(c4.t-nearWrap<3000,"stall bounded in millis");
    Clock c5;Reader r5{payload(8192)};Writer w5(c5);r5.failAt=1023;
    check(MediaTransfer::run(r5,w5,c5,r5.v.size())==Result::ReadError&&w5.v.size()==1023,"file read fault aborts partial body");
    Clock c6;Reader r6{payload(5000)};Writer w6(c6);w6.impossible=true;
    check(MediaTransfer::run(r6,w6,c6,r6.v.size())==Result::WriteError,"impossible socket count rejected");
    Clock c7;Reader r7{payload(5000)};Writer w7(c7);r7.impossible=true;
    check(MediaTransfer::run(r7,w7,c7,r7.v.size())==Result::ReadError,"impossible filesystem count rejected");
    Clock c8;Reader r8{payload(200000)};Writer w8(c8);w8.maxWrite=128;w8.writeDelay=100;
    check(MediaTransfer::run(r8,w8,c8,r8.v.size())==Result::TimedOut,"slow but progressing client total deadline");
    check(c8.t<=MediaTransfer::TotalLimitMs+101,"total duration bounded by one write");
    Clock c9;Reader r9{payload(0)};Writer w9(c9);
    check(MediaTransfer::run(r9,w9,c9,0)==Result::Complete&&r9.readCalls==0,"empty body no buffer work");
    std::mt19937 rng(44);
    // Randomized partial read/write, abort, corruption and timer wrap.
    for(unsigned i=0;i<1000;++i){
        Clock c;c.t=rng();const size_t n=1+rng()%20000;Reader r{payload(n)};
        r.limit=1+rng()%512;Writer w(c);w.maxWrite=1+rng()%512;
        if(i%3==0)w.disconnectAt=rng()%n;
        if(i%3==1)r.failAt=rng()%n;
        const auto result=MediaTransfer::run(r,w,c,n);
        if(i%3==0)check(result==Result::Disconnected&&w.v.size()==w.disconnectAt,"random disconnect");
        else if(i%3==1)check(result==Result::ReadError&&w.v.size()==r.failAt,"random read fault");
        else check(result==Result::Complete&&w.v==r.v,"random complete");
        check(std::equal(w.v.begin(),w.v.end(),r.v.begin()),"random transmitted bytes all exact prefix");
    }
    std::cout<<ok<<" PASS / "<<bad<<" FAIL (runtime policy + bounded transfer incl 1000 randomized cases)\n";
    std::cout<<"1.8MB fixture: "<<r1.readCalls<<" read chunks, "<<w1.writeCalls<<" partial write calls, "<<c1.yields<<" cooperative yields, max reader/writer request "<<r1.maxRequest<<"/"<<w1.maxRequest<<" bytes\n";
    return bad?1:0;
}
