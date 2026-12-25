// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/Timer.h"
#include <iostream>
#include <string>
#include <random>
#include <limits>

static int passed=0,failed=0;
static void check(bool result,const std::string& msg) {
    if(result)++passed;else{++failed;std::cerr<<"FAIL "<<msg<<"\n";}
}
using State=CountdownTimer::State;
int main(){
    CountdownTimer t;
    check(t.state()==State::Idle&&std::string(t.stateName())=="idle","default idle");
    check(t.durationSeconds()==300&&t.remainingMs(0)==300000&&t.remainingSeconds(0)==300,"default 5 minutes");
    check(t.generation()==0&&!t.completed(),"fresh generation");
    check(!t.start(0,0)&&!t.start(10801,0)&&!t.start(std::numeric_limits<uint32_t>::max(),0),"start bounds");
    check(!t.setDuration(0)&&!t.setDuration(10801),"duration bounds");
    check(!t.pause(0)&&!t.resume(0),"invalid actions while idle");
    t.reset();check(t.generation()==0,"idle reset idempotent");
    check(t.setDuration(1)&&t.remainingMs(123)==1000&&t.generation()==1,"configure idle");
    check(t.setDuration(1)&&t.generation()==1,"configure idempotent");
    check(t.start(1,1000)&&t.state()==State::Running&&std::string(t.stateName())=="running","start");
    check(t.generation()==2&&t.remainingSeconds(1001)==1&&t.remainingMs(1999)==1,"round upward until exact deadline");
    check(!t.setDuration(5)&&!t.resume(1100),"running guards");
    check(t.pause(1450)&&t.state()==State::Paused&&std::string(t.stateName())=="paused","pause");
    check(t.remainingMs(1460)==550&&t.remainingMs(10000000)==550,"pause retains subsecond precision");
    check(t.generation()==3&&!t.pause(1500),"pause idempotent error");
    check(t.resume(100000)&&t.state()==State::Running&&t.generation()==4,"resume from exact remainder");
    check(t.remainingMs(100549)==1&&t.remainingSeconds(100549)==1,"resume deadline precision");
    t.update(100549);check(!t.completed(),"not premature completion");
    t.update(100550);check(t.completed()&&std::string(t.stateName())=="finished"&&t.remainingMs(100551)==0,"exact finished");
    auto revision=t.generation();t.update(100999);check(t.generation()==revision,"finish one edge only");
    check(!t.pause(100999)&&!t.resume(100999)&&!t.setDuration(1),"finished guards");
    t.reset();check(t.state()==State::Idle&&t.remainingMs(100999)==1000&&t.generation()==revision+1,"reset configured duration");
    check(t.start(10800,0xfffffff0u),"start max across wrap");
    check(t.remainingMs(0x00000010u)==10800000u-32u,"max duration wrap exact");
    check(t.pause(0x000003F0u)&&t.remainingMs(0xfffffff0u)==10800000u-1024u,"max duration pause across wrap");
    check(t.resume(0xfffffff0u),"max duration resume near wrap");
    t.update(uint32_t(0xfffffff0u+10800000u-1024u));
    check(t.completed(),"max duration finish across wrap");
    t.reset();check(t.remainingSeconds(0)==10800,"reset max duration");
    check(t.start(5,1000),"restart idle");
    check(t.start(2,2000)&&t.durationSeconds()==2&&t.remainingMs(2001)==1999,"explicit start replaces in-flight timer");
    check(!t.pause(4000)&&t.completed(),"late pause completes instead of resurrecting");
    check(t.start(1,0xfffffff0u),"start after finish");
    t.update(uint32_t(0xfffffff0u+999u));check(!t.completed()&&t.remainingSeconds(983u)==1,"one second wrap not prematurely done");
    t.update(uint32_t(0xfffffff0u+1000u));check(t.completed(),"one second finish wrap");
    // Large deterministic matrix of random wrap-safe intervals and pauses.
    std::mt19937 rng(0xA026u);
    for(unsigned n=0;n<10000;++n){
        CountdownTimer a;
        const uint32_t sec=1+rng()%CountdownTimer::MaxSeconds;
        const uint32_t dur=sec*1000u, start=rng(), before=rng()%dur, later=rng();
        bool ok=a.start(sec,start);
        ok&=a.remainingMs(start+before)==dur-before;
        ok&=a.pause(start+before);
        ok&=a.remainingMs(later)==dur-before;
        ok&=a.resume(later);
        a.update(later+dur-before-1u);
        ok&=!a.completed()&&a.remainingMs(later+dur-before-1u)==1u;
        a.update(later+dur-before);
        ok&=a.completed()&&a.remainingSeconds(later+dur-before)==0;
        a.reset();ok&=a.state()==State::Idle&&a.durationSeconds()==sec;
        check(ok,"randomized timeline "+std::to_string(n));
    }
    std::cout<<passed<<" PASS / "<<failed<<" FAIL\n";
    return failed?1:0;
}
