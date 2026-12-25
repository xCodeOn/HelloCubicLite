// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/Settings.h"
#include "config/ConfigManager.h"
#include <LittleFS.h>
#include <cstring>
#include <memory>
#include <new>
#include <utility>
extern ConfigManager configManager;
Settings settings;
namespace {
bool fileCrc(const char* path,bool& exists,uint32_t& result){
  exists=LittleFS.exists(path);result=0;
  if(!exists)return true;
  auto f=LittleFS.open(path,"r");
  if(!f||!f.size()||f.size()>4096)return false;
  size_t remaining=f.size();uint32_t crc=0xffffffffu;
  while(remaining--){
    const int byte=f.read();if(byte<0)return false;
    crc^=uint8_t(byte);for(uint8_t bit=0;bit<8;bit++)crc=(crc>>1)^((crc&1)?0xedb88320u:0);
  }
  f.close();result=~crc;return true;
}
bool reconcileKey(){
  if(!configManager.secure.weatherPending())return true;
  bool exists;uint32_t crc;
  return fileCrc("/settings.json",exists,crc)&&configManager.secure.resolveWeatherKey(exists,crc);
}
}
bool Settings::load() {
  if(!reconcileKey()||!configManager.secure.getChecked("weather_key",weatherKey))return false;
  auto f=LittleFS.open("/settings.json","r");
  if(!f||!f.size()||f.size()>4096)return false;
  JsonDocument d;if(deserializeJson(d,f)||d.overflowed()||!d.is<JsonObject>())return false;
  f.close();d.remove("weatherKey"); // NVS is sole authority for protected credential
  std::unique_ptr<Settings> candidate(new(std::nothrow) Settings(*this));
  if(!candidate||!candidate->textMatches(*this))return false;
  String err;if(!candidate->apply(d.as<JsonObjectConst>(),err))return false;
  *this=std::move(*candidate);
  return true;
}
bool Settings::save() const {
  if(!reconcileKey())return false;
  String oldKey;if(!configManager.secure.getChecked("weather_key",oldKey))return false;
  const bool keyChanged=oldKey!=weatherKey;
  // Release the serialization doc and File handle before EEPROM transaction.
  {
    JsonDocument d;json(d.to<JsonObject>());d.remove("weatherKeySet");
    if(d.overflowed())return false;
    const auto expected=measureJson(d);
    if(!expected||expected>4096)return false;
    auto f=LittleFS.open("/settings.tmp","w");if(!f)return false;
    const auto n=serializeJson(d,f);f.close();
    if(n!=expected){LittleFS.remove("/settings.tmp");return false;}
    auto check=LittleFS.open("/settings.tmp","r");
    if(!check||check.size()!=expected){check.close();LittleFS.remove("/settings.tmp");return false;}
    check.close();
  }
  // Protected pending key record only when key changed. Its target CRC is of
  // the complete serialized settings file; a reboot between EEPROM and the
  // LittleFS atomic rename restores the old key or completes the commit.
  uint32_t targetCrc=0;bool tempExists=false;
  if(keyChanged&&(!fileCrc("/settings.tmp",tempExists,targetCrc)||!tempExists||
     !configManager.secure.beginWeatherKey(weatherKey.c_str(),targetCrc))){
    LittleFS.remove("/settings.tmp");return false;
  }
  if(!LittleFS.rename("/settings.tmp","/settings.json")){
    LittleFS.remove("/settings.tmp");
    if(keyChanged)reconcileKey(); // if EEPROM fails, pending remains for recovery on boot
    return false;
  }
  if(keyChanged){bool exists;uint32_t actual;
    if(!fileCrc("/settings.json",exists,actual)||!exists||actual!=targetCrc){reconcileKey();return false;}
    if(!configManager.secure.resolveWeatherKey(true,actual))return false;
  }
  return true;
}
