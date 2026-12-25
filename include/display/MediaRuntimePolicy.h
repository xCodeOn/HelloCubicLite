// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
namespace MediaRuntime {
constexpr uint32_t FailureGapMs=120;
constexpr uint32_t CycleRetryMs=3000;
constexpr uint32_t TransferQuietMs=250;
constexpr uint32_t NetworkPressureHeap=3500; // emergency only; ordinary status polls retain decoder
constexpr uint32_t GifReserveHeap=4096;
constexpr uint32_t AllocatorMargin=64;
inline bool emergencyNetworkPressure(size_t freeHeap){return freeHeap<NetworkPressureHeap;}
inline bool bulkTransfer(size_t bytes,size_t freeHeap){return bytes>16384u||freeHeap<8000u;}

// A one-candidate-per-tick policy. If a failed candidate wrapped around the
// lexical directory order, or the album is empty, pause longer instead of
// rescanning/redecoding a whole broken library inside a single loop.
struct Retry {
    uint32_t at=0;
    bool waiting=false;
    bool ready(uint32_t now){if(waiting&&int32_t(now-at)>=0)waiting=false;return !waiting;}
    void clear(){waiting=false;}
    void failure(uint32_t now,bool cycleOrEmpty){
        at=now+(cycleOrEmpty?CycleRetryMs:FailureGapMs);waiting=true;
    }
};
struct TransferGate {
    uint32_t at=0;
    bool waiting=false;
    bool ready(uint32_t now){if(waiting&&int32_t(now-at)>=0)waiting=false;return !waiting;}
    void extend(uint32_t now){at=now+TransferQuietMs;waiting=true;}
    void clear(){waiting=false;}
};
inline bool allowGifIram(size_t freeHeap,size_t largest,size_t bytes){
    return freeHeap>=bytes&&freeHeap-bytes>=512u&&largest>=bytes&&largest-bytes>=AllocatorMargin;
}
inline bool allowGif(size_t freeHeap,size_t largest,size_t bytes){
    return freeHeap>=bytes&&freeHeap-bytes>=GifReserveHeap+AllocatorMargin&&
           largest>=bytes&&largest-bytes>=AllocatorMargin;
}
} // namespace MediaRuntime
