// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/Timer.h"
namespace SmartTools {
enum class Mode:uint8_t { Timer,Pomodoro,Stopwatch };
enum class Phase:uint8_t { Work,Break };
struct Snapshot {
 Mode mode=Mode::Timer;
 CountdownTimer::State state=CountdownTimer::State::Idle;
 Phase phase=Phase::Work;
 uint32_t seconds=0,durationSeconds=0;
 bool alertActive=false;
 char alertLabel[33]={};
};
Snapshot snapshot(uint32_t now);
void update(uint32_t now);
void selectTimer();
bool start(Mode mode,uint32_t now,uint32_t duration=1500,uint32_t breakSeconds=300);
bool pause(uint32_t now);
bool resume(uint32_t now);
void reset();
void alert(const char* label,uint32_t now);
void dismiss();
uint32_t generation();
const char* modeName(Mode);
const char* stateName(CountdownTimer::State);
}
