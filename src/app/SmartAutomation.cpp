// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/SmartAutomation.h"
#include <LittleFS.h>
namespace SmartAutomation {
bool load(){
  auto f=LittleFS.open("/automation.json","r");
  if(!f||!f.size()||f.size()>2048)return false;
  JsonDocument d;Config candidate;String error;
  if(deserializeJson(d,f)||d.overflowed()||!parse(d.as<JsonObjectConst>(),candidate,error))return false;
  assign(candidate);return true;
}
bool save(const Config& cfg){
  JsonDocument d;json(cfg,d.to<JsonObject>());
  if(d.overflowed()||measureJson(d)>2048)return false;
  auto f=LittleFS.open("/automation.tmp","w");if(!f)return false;
  size_t written=serializeJson(d,f);f.close();
  if(written!=measureJson(d)||!LittleFS.rename("/automation.tmp","/automation.json")){LittleFS.remove("/automation.tmp");return false;}
  return true;
}
}
