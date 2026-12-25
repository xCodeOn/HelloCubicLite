// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/SettingsBackup.h"
#include <utility>
namespace SettingsBackup {
bool snapshot(const Settings& settings,JsonObject out){
  out["schema"]=1;auto o=out["settings"].to<JsonObject>();
  settings.json(o);o.remove("weatherKeySet");o.remove("weatherMedia");
  return !o.isNull();
}
bool restore(JsonObjectConst backup,Settings& candidate,String& error){
  if(backup.size()!=2||!backup["schema"].is<uint8_t>()||backup["schema"].as<uint8_t>()!=1||!backup["settings"].is<JsonObjectConst>()){
    error="Некорректная копия настроек";return false;
  }
  JsonDocument allowed;candidate.json(allowed.to<JsonObject>());allowed.remove("weatherKeySet");allowed.remove("weatherMedia");
  if(allowed.overflowed()){error="Недостаточно памяти";return false;}
  auto obj=backup["settings"].as<JsonObjectConst>();
  for(auto item:obj){auto k=item.key();if(!Settings::validText(k.c_str(),k.size())||!allowed.containsKey(k.c_str())){error="Копия содержит запрещённое поле";return false;}}
  Settings next=candidate;if(!next.textMatches(candidate)){error="Недостаточно памяти";return false;}
  if(!next.apply(obj,error))return false;
  candidate=std::move(next);return true;
}
}
