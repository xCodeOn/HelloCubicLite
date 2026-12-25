// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
namespace MediaTransfer {
constexpr size_t ChunkBytes=512;
constexpr uint32_t IdleLimitMs=2500;
constexpr uint32_t TotalLimitMs=60000;
enum class Result:uint8_t { Complete,Disconnected,TimedOut,ReadError,WriteError };
// Reader exposes read(uint8_t*,size_t), Writer connected()/write(), Clock now()/yield().
// Socket writes have a separate finite platform timeout. Check time limits even
// after partial sends, never report a partial Content-Length body as success.
template<class Reader,class Writer,class Clock>
Result run(Reader& in,Writer& out,Clock& clock,size_t total){
    uint8_t bytes[ChunkBytes];
    const uint32_t start=clock.now();uint32_t progress=start;
    auto state=[&](){
        if(!out.connected())return Result::Disconnected;
        const uint32_t now=clock.now();
        if(now-start>=TotalLimitMs||now-progress>=IdleLimitMs)return Result::TimedOut;
        return Result::Complete;
    };
    size_t remaining=total;
    while(remaining){
        const auto before=state();if(before!=Result::Complete)return before;
        const size_t count=remaining<ChunkBytes?remaining:ChunkBytes;
        const size_t got=in.read(bytes,count);
        if(!got||got>count)return Result::ReadError;
        size_t sent=0;
        while(sent<got){
            const auto prior=state();if(prior!=Result::Complete)return prior;
            const size_t wrote=out.write(bytes+sent,got-sent);
            if(wrote>got-sent)return Result::WriteError;
            if(wrote){sent+=wrote;remaining-=wrote;progress=clock.now();}
            clock.yield();
        }
    }
    return Result::Complete;
}
} // namespace MediaTransfer
