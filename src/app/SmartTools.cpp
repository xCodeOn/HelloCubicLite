// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/SmartTools.h"
#include <cstring>
namespace SmartTools {
using State=CountdownTimer::State;
namespace {
Mode mode=Mode::Timer;Phase phase=Phase::Work;
State stopwatch=State::Idle;
uint32_t held=0,epoch=0,workSeconds=1500,breakSeconds=300,revision=0,alertAt=0,lastTimerRevision=0;
bool alarm=false;
char label[33]{};
constexpr uint32_t maxStopwatchMs=24u*3600u*1000u;
constexpr uint32_t alertMs=30000u;
uint32_t elapsed(uint32_t now){
  if(stopwatch!=State::Running)return held;
  auto delta=now-epoch;
  return delta>=maxStopwatchMs-held?maxStopwatchMs:held+delta;
}
}
const char* modeName(Mode m){return m==Mode::Timer?"timer":m==Mode::Pomodoro?"pomodoro":"stopwatch";}
const char* stateName(State s){switch(s){case State::Running:return "running";case State::Paused:return "paused";case State::Finished:return "finished";default:return "idle";}}
uint32_t generation(){return revision;}
void alert(const char* text,uint32_t now){if(!text||!*text)text="Время";strncpy(label,text,sizeof(label)-1);label[sizeof(label)-1]=0;alarm=true;alertAt=now;++revision;}
void dismiss(){if(alarm){alarm=false;++revision;}}
Snapshot snapshot(uint32_t now){
  Snapshot out;out.mode=mode;out.phase=phase;
  out.alertActive=alarm&&(now-alertAt)<alertMs;memcpy(out.alertLabel,label,sizeof(label));
  if(mode==Mode::Stopwatch){out.state=stopwatch;out.seconds=elapsed(now)/1000;out.durationSeconds=maxStopwatchMs/1000;}
  else{out.state=countdownTimer.state();out.seconds=countdownTimer.remainingSeconds(now);out.durationSeconds=countdownTimer.durationSeconds();}
  return out;
}
void selectTimer(){if(mode!=Mode::Timer){countdownTimer.reset();mode=Mode::Timer;++revision;}}
bool start(Mode next,uint32_t now,uint32_t duration,uint32_t rest){
  if(next==Mode::Pomodoro&&(duration<60||duration>10800||rest<60||rest>3600))return false;
  if(next==Mode::Timer&&(duration<1||duration>CountdownTimer::MaxSeconds))return false;
  dismiss();
  mode=next;phase=Phase::Work;
  if(mode==Mode::Stopwatch){countdownTimer.reset();held=0;epoch=now;stopwatch=State::Running;}
  else{workSeconds=duration;breakSeconds=rest;countdownTimer.start(duration,now);lastTimerRevision=countdownTimer.generation();}
  ++revision;return true;
}
void update(uint32_t now){
  if(alarm&&now-alertAt>=alertMs)dismiss();
  if(mode==Mode::Stopwatch){if(stopwatch==State::Running&&elapsed(now)==maxStopwatchMs){held=maxStopwatchMs;stopwatch=State::Finished;++revision;alert("Секундомер",now);}return;}
  countdownTimer.update(now);
  if(lastTimerRevision!=countdownTimer.generation()){
    lastTimerRevision=countdownTimer.generation();++revision;
    if(countdownTimer.completed()){
      if(mode==Mode::Pomodoro){
        phase=phase==Phase::Work?Phase::Break:Phase::Work;
        alert(phase==Phase::Break?"Перерыв":"Работа",now);
        countdownTimer.start(phase==Phase::Break?breakSeconds:workSeconds,now);
        lastTimerRevision=countdownTimer.generation();
      }else alert("Таймер",now);
    }
  }
}
bool pause(uint32_t now){
  update(now);
  if(mode==Mode::Stopwatch){if(stopwatch!=State::Running)return false;held=elapsed(now);stopwatch=State::Paused;}
  else if(!countdownTimer.pause(now))return false;
  ++revision;return true;
}
bool resume(uint32_t now){
  if(mode==Mode::Stopwatch){if(stopwatch!=State::Paused)return false;epoch=now;stopwatch=State::Running;}
  else if(!countdownTimer.resume(now))return false;
  ++revision;return true;
}
void reset(){dismiss();if(mode==Mode::Stopwatch){stopwatch=State::Idle;held=0;}else{countdownTimer.reset();if(mode==Mode::Pomodoro){phase=Phase::Work;countdownTimer.setDuration(workSeconds);}}lastTimerRevision=countdownTimer.generation();++revision;}
}
