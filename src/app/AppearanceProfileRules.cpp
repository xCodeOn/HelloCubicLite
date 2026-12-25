// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/AppearanceProfiles.h"
#include <cstring>

#include <utility>
namespace AppearanceProfiles {
static const char* const keys[]={
  "theme","brightness","nightEnabled","nightStart","nightEnd","nightBrightness",
  "accent","hourColor","minuteColor","secondColor","dateFormat","hour24","blinkColon","clockFont",
  "palette","clockScale","cardStyle","weatherLook","showHumidity","showWeatherIcon",
  "animationEnabled","animationSpeed","showSeconds","showDate","showForecast","clockTitle",
  "countdownDate","countdownLabel","themeAutoSwitch","themeInterval","themeSequence",
  "worldOffset","worldLabel","layoutSlots","layoutTitle","photoTransition","layoutRects"
};
bool validSlot(uint8_t s){return s>=1&&s<=count;}
bool validName(JsonVariantConst value){
  if(!value.is<const char*>())return false;
  auto s=value.as<JsonString>();
  return s.size()>0&&s.size()<=32&&s.c_str()[0]!=' '&&s.c_str()[s.size()-1]!=' '&&Settings::validText(s.c_str(),s.size());
}
Action parseRequest(JsonObjectConst request,uint8_t& slot){
  if(!request["slot"].is<uint8_t>()||!validSlot(request["slot"].as<uint8_t>())||
     !request["action"].is<const char*>())return Action::invalid;
  auto action=request["action"].as<JsonString>();
  if(!Settings::validText(action.c_str(),action.size()))return Action::invalid;
  slot=request["slot"].as<uint8_t>();
  if(action.size()==4&&strcmp(action.c_str(),"save")==0&&request.size()==3&&validName(request["name"]))return Action::save;
  if(action.size()==5&&strcmp(action.c_str(),"apply")==0&&request.size()==2)return Action::apply;
  if(action.size()==6&&strcmp(action.c_str(),"delete")==0&&request.size()==2)return Action::remove;
  return Action::invalid;
}
bool snapshot(const Settings& s,JsonObject out){
  JsonDocument full;s.json(full.to<JsonObject>());
  if(full.overflowed())return false;
  for(const char* key:keys)if(!out[key].set(full[key]))return false;
  return true;
}
bool decode(JsonObjectConst profile,Settings& candidate,String& name,String& error){
  if(!profile["schema"].is<uint8_t>()||(profile["schema"].as<uint8_t>()!=1&&profile["schema"].as<uint8_t>()!=2&&profile["schema"].as<uint8_t>()!=3)||
     !validName(profile["name"])||!profile["look"].is<JsonObjectConst>()){
    error="Повреждён профиль оформления";return false;
  }
  auto look=profile["look"].as<JsonObjectConst>();
  // Strict complete schema guarantees future files cannot silently modify network, auth or media.
  const uint8_t schema=profile["schema"].as<uint8_t>();
  const size_t count=sizeof(keys)/sizeof(*keys)-(schema==1?6:schema==2?1:0);
  if(look.size()!=count){error="Неполный профиль оформления";return false;}
  for(size_t i=0;i<count;i++)if(!look.containsKey(keys[i])){error="Неизвестный параметр профиля";return false;}
  Settings next=candidate;if(!next.textMatches(candidate)){error="Недостаточно памяти";return false;}
  if(!next.apply(look,error))return false;
  candidate=std::move(next);name=profile["name"].as<const char*>();
  return true;
}
}
