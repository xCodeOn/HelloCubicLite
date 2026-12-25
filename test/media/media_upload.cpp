// SPDX-License-Identifier: GPL-3.0-or-later
#include "display/MediaUploadState.h"
#include <iostream>
#include <random>
#include <limits>
#include <algorithm>
static int p=0,f=0;
void check(bool b,const char* why){if(b)++p;else{++f;std::cerr<<"FAIL "<<why<<"\n";}}
int main(){
    MediaUploadState s;
    check(!s.needsSettlement(false,false),"idle no cleanup/write");
    check(!s.canWrite(1)&&!s.finish(0),"no unstarted data");
    s.start();s.limit=1000;
    check(s.started&&s.canWrite(1000)&&!s.canWrite(1001)&&!s.canWrite(std::numeric_limits<size_t>::max()),"capacity bounds no overflow");
    check(s.commitWrite(400,400)&&s.received==400,"append verified chunk");
    check(!s.canWrite(601)&&s.canWrite(600),"remaining capacity exact");
    check(!s.commitWrite(200,199)&&s.failed&&!s.canWrite(1),"short write poisons session");
    check(!s.finish(400)&&!s.readyToPublish(400),"failed session cannot finalize even matching prior bytes");
    check(s.needsSettlement(false,false),"closed failed session remains unsettled");
    s.reset();check(!s.needsSettlement(false,false),"abandoned reset allows next request");
    s.start();s.limit=1000;check(s.commitWrite(1000,1000)&&s.finish(1000),"full exact file");
    check(!s.readyToPublish(999)&&s.readyToPublish(1000),"disk size reverified before rename");
    check(s.needsSettlement(false,false),"parser abort after FILE_END still abandoned");
    s.reset();check(!s.needsSettlement(false,false),"post-response reset safe");
    check(s.needsSettlement(true,false)&&s.needsSettlement(false,true),"orphan file/error caught");
    s.start();s.limit=10;check(!s.finish(0),"empty file rejected");
    s.reset();s.start();s.limit=10;s.commitWrite(5,5);
    check(!s.finish(6)&&!s.readyToPublish(5),"multipart total mismatch rejected");
    s.fail();check(!s.finish(5),"cannot recover same request after failure");
    // Randomized size, chunking, injected short writes, abort before/after END,
    // declared sizes and persisted staging size. Never publish partial data.
    std::mt19937 rng(0xc0be);
    for(unsigned i=0;i<2000;++i){
        s.reset();s.start();const size_t total=1+rng()%30000;s.limit=total;
        const size_t failChunk=i%5==0?rng()%8:SIZE_MAX;
        bool good=true;size_t pos=0,chunk=0;
        while(pos<total){
            const size_t n=std::min(total-pos,size_t(1+rng()%2048));
            const size_t actual=chunk++==failChunk?n-1:n;
            if(!s.commitWrite(n,actual)){good=false;break;}
            pos+=n;
        }
        const bool finished=s.finish(total);
        check(finished==good,"randomized exact multipart completion");
        check(s.readyToPublish(total)==good,"randomized publish guard");
        check(!s.readyToPublish(total-1),"randomized truncated stage cannot publish");
        check(s.needsSettlement(false,false),"parser-discarded request always unsettled");
        s.reset();check(!s.needsSettlement(false,false)&&!s.readyToPublish(total),"settle resets stale request");
    }
    std::cout<<p<<" PASS / "<<f<<" FAIL (upload lifecycle incl 2000 randomized multipart cases)\n";return f?1:0;
}
