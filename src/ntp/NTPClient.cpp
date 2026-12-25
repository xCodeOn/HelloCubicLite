// SPDX-License-Identifier: GPL-3.0-or-later
/* Derived from GeekMagic Open Firmware, Copyright (C) 2026 Times-Z. */
#include "ntp/NTPClient.h"
#include <time.h>
#include <lwip/apps/sntp.h>
#include <coredecls.h>
#include "wireless/WiFiManager.h"
#include "config/ConfigManager.h"
extern ConfigManager configManager;
namespace {
volatile bool clockSet=false;
constexpr time_t VALID_EPOCH=1600000000;
}
NTPClient::NTPClient()=default;
void NTPClient::begin(uint32_t seconds,uint8_t retries){
  _syncIntervalSeconds=seconds<60?60:seconds>86400?86400:seconds;
  _maxRetries=retries>8?8:retries;
  _nextSyncAttemptMs=millis();_state=State::Waiting;
  settimeofday_cb([](){clockSet=true;});
}
void NTPClient::loop(){
  const uint32_t now=millis();
  if(!WiFiManager::isConnected()){
    if(_started){sntp_stop();_started=false;}
    _state=State::Offline;_attempts=0;_nextSyncAttemptMs=now;
    // Keep last real timestamp and result. Local RTC continues while powered.
    return;
  }
  if(clockSet){
    clockSet=false;const time_t ts=time(nullptr);
    if(ts>VALID_EPOCH){
      _lastSync=ts;_lastOk=true;_state=State::Synced;
      _attempts=0;_nextSyncAttemptMs=now+_syncIntervalSeconds*1000UL;
    }
  }
  if(!_started||int32_t(now-_nextSyncAttemptMs)>=0){performSync();return;}
  if(_state==State::Syncing&&now-_startedAt>=20000u){
    _lastOk=false;_state=State::Retry;
    if(_attempts<_maxRetries)++_attempts;
    const uint32_t wait=60000u*(1u<<(_attempts>3?3:_attempts));
    _nextSyncAttemptMs=now+wait;
  }
}
bool NTPClient::syncNow(bool force){
  if(!WiFiManager::isConnected()){_state=State::Offline;return false;}
  const uint32_t now=millis();
  // Report accepted while the existing request is in flight or recent. Do not
  // repeatedly stop/reconfigure SNTP under browser retries or duplicate clicks.
  if(!force&&_started&&now-_startedAt<10000u)return true;
  _attempts=0;performSync();return true;
}
void NTPClient::performSync(){
  const char* configured=configManager.getNtpServer();
  const char* first=configured&&configured[0]?configured:"pool.ntp.org";
  configTime(0,0,first,"time.google.com","time.cloudflare.com");
  _started=true;_startedAt=millis();
  _nextSyncAttemptMs=_startedAt+60000u;_state=State::Syncing;
}
bool NTPClient::lastSyncOk()const{return _lastOk;}
time_t NTPClient::lastSyncTime()const{return _lastSync;}
String NTPClient::lastStatus()const{
  switch(_state){
   case State::Offline:return F("Сеть недоступна");
   case State::Syncing:return F("Синхронизация...");
   case State::Retry:return F("Повторная попытка");
   case State::Synced:return F("Время синхронизировано");
   default:return F("Ожидание Wi-Fi");
  }
}
