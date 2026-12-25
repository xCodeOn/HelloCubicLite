// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/AppearanceProfiles.h"
#include <LittleFS.h>
namespace AppearanceProfiles {
static void pathFor(uint8_t slot,char (&path)[16]){
  snprintf(path,sizeof(path),"/look%u.json",unsigned(slot));
}
Result read(uint8_t slot,Settings& candidate,String& name,String& error){
  if(!validSlot(slot))return Result::invalid;
  char path[16];pathFor(slot,path);
  if(!LittleFS.exists(path))return Result::missing;
  auto f=LittleFS.open(path,"r");
  if(!f)return Result::storage;
  JsonDocument d;
  if(!f.size()||f.size()>maxBytes||deserializeJson(d,f)||d.overflowed())return Result::invalid;
  f.close();
  return decode(d.as<JsonObjectConst>(),candidate,name,error)?Result::ok:Result::invalid;
}
Result save(uint8_t slot,const String& name,const Settings& s){
  if(!validSlot(slot))return Result::invalid;
  JsonDocument d;d["schema"]=3;d["name"]=name.c_str();
  if(!validName(d["name"]))return Result::invalid;
  if(!snapshot(s,d["look"].to<JsonObject>()))return Result::storage;
  auto length=measureJson(d);
  if(d.overflowed()||!length||length>maxBytes)return Result::storage;
  char path[16];pathFor(slot,path);
  constexpr const char* temp="/look.tmp";
  auto f=LittleFS.open(temp,"w");
  if(!f)return Result::storage;
  size_t written=serializeJson(d,f);f.close();
  if(written!=length||!LittleFS.rename(temp,path)){
    LittleFS.remove(temp);return Result::storage;
  }
  return Result::ok;
}
Result remove(uint8_t slot){
  if(!validSlot(slot))return Result::invalid;
  char path[16];pathFor(slot,path);
  if(!LittleFS.exists(path))return Result::missing;
  return LittleFS.remove(path)?Result::ok:Result::storage;
}
}
