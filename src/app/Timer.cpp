// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/Timer.h"

CountdownTimer countdownTimer;
static_assert(CountdownTimer::MaxSeconds*1000u < 0x80000000u,
              "Timer duration must fit in an unambiguous half of the 32-bit millis range");

bool CountdownTimer::setDuration(uint32_t seconds) noexcept {
    if(status!=State::Idle || !valid(seconds))return false;
    const uint32_t next=seconds*1000u;
    if(next!=duration){duration=next;held=duration;++revision;}
    return true;
}
bool CountdownTimer::start(uint32_t seconds,uint32_t now) noexcept {
    if(!valid(seconds))return false;
    duration=seconds*1000u;
    held=duration;
    epoch=now;
    status=State::Running;
    ++revision;
    return true;
}
uint32_t CountdownTimer::remainingMs(uint32_t now) const noexcept {
    switch(status){
    case State::Idle:return duration;
    case State::Paused:return held;
    case State::Finished:return 0;
    case State::Running:{
        // Unsigned subtraction is correct across millis() wrap. Device loop
        // services update frequently, much faster than the 49-day wrap interval.
        const uint32_t elapsed=now-epoch;
        return elapsed>=held?0u:held-elapsed;
    }}
    return 0;
}
uint32_t CountdownTimer::remainingSeconds(uint32_t now) const noexcept {
    const uint32_t ms=remainingMs(now);
    // Display 1, never 0, while there is any fraction of a second remaining.
    return (ms+999u)/1000u;
}
void CountdownTimer::update(uint32_t now) noexcept {
    if(status==State::Running&&remainingMs(now)==0u){
        held=0;status=State::Finished;++revision;
    }
}
bool CountdownTimer::pause(uint32_t now) noexcept {
    update(now);
    if(status!=State::Running)return false;
    held=remainingMs(now);
    status=State::Paused;
    ++revision;
    return true;
}
bool CountdownTimer::resume(uint32_t now) noexcept {
    if(status!=State::Paused||held==0)return false;
    epoch=now;
    status=State::Running;
    ++revision;
    return true;
}
void CountdownTimer::reset() noexcept {
    if(status==State::Idle)return;
    held=duration;epoch=0;status=State::Idle;++revision;
}
const char* CountdownTimer::stateName() const noexcept {
    switch(status){
    case State::Idle:return "idle";
    case State::Running:return "running";
    case State::Paused:return "paused";
    case State::Finished:return "finished";
    }
    return "idle";
}
