// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
namespace WifiRecovery {
// No storage writes/reboots. All durations use unsigned monotonic subtraction.
struct Actions { bool retry=false,openAp=false; };
class Policy {
  bool offline=false,everOnline=false;
  uint32_t since=0,lastRetry=0,lastAp=0,retryDelay=20000;
public:
  void stationStarted(uint32_t now){offline=true;since=lastRetry=lastAp=now;retryDelay=20000;}
  void online(){offline=false;everOnline=true;retryDelay=20000;}
  Actions tick(uint32_t now,bool connected,bool stationWanted,bool apActive,bool paused){
    if(connected){online();return {};}
    if(!stationWanted){offline=false;return {};}
    if(!offline)stationStarted(now);
    if(paused)return {};
    Actions out;
    const uint32_t apDelay=everOnline?60000u:12000u;
    if(!apActive&&now-since>=apDelay&&now-lastAp>=12000u){out.openAp=true;lastAp=now;}
    if(now-lastRetry>=retryDelay){out.retry=true;lastRetry=now;retryDelay=retryDelay<60000u?retryDelay*2u:120000u;if(retryDelay>120000u)retryDelay=120000u;}
    return out;
  }
};
}
