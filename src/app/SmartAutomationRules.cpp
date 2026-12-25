// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/SmartAutomation.h"
#include <cstring>
namespace SmartAutomation {
bool parse(JsonObjectConst request,Config& out,String& error){
  auto bad=[&](){error="Некорректное расписание";return false;};
  if(request.size()!=2||!request["rules"].is<JsonArrayConst>()||!request["alarms"].is<JsonArrayConst>())return bad();
  auto rules=request["rules"].as<JsonArrayConst>(),alarms=request["alarms"].as<JsonArrayConst>();
  if(rules.size()>maxRules||alarms.size()>maxAlarms)return bad();
  Config next;
  auto common=[](JsonObjectConst item,uint8_t& days,uint16_t& minute,bool& enabled){
    if(!item["days"].is<uint8_t>()||!item["minute"].is<uint16_t>()||!item["enabled"].is<bool>())return false;
    days=item["days"].as<uint8_t>();minute=item["minute"].as<uint16_t>();enabled=item["enabled"].as<bool>();
    return days>=1&&days<=127&&minute<=1439;
  };
  for(auto value:rules){
    auto item=value.as<JsonObjectConst>();auto& rule=next.rules[next.ruleCount++];
    if(item.size()!=5||!common(item,rule.days,rule.minute,rule.enabled)||
       !item["theme"].is<const char*>()||!item["brightness"].is<uint8_t>())return bad();
    auto theme=item["theme"].as<JsonString>();
    if(!Settings::validText(theme.c_str(),theme.size()))return bad();
    rule.theme=Settings::themeIndex(theme.c_str());rule.brightness=item["brightness"].as<uint8_t>();
    if(rule.theme>=Settings::themeCount||rule.brightness>100)return bad();
  }
  for(auto value:alarms){
    auto item=value.as<JsonObjectConst>();auto& alarm=next.alarms[next.alarmCount++];
    if(item.size()!=4||!common(item,alarm.days,alarm.minute,alarm.enabled)||!item["label"].is<const char*>())return bad();
    auto label=item["label"].as<JsonString>();
    if(!label.size()||label.size()>32||!Settings::validText(label.c_str(),label.size()))return bad();
    memcpy(alarm.label,label.c_str(),label.size());alarm.label[label.size()]=0;
  }
  out=next;return true;
}
void json(const Config& cfg,JsonObject out){
  auto rules=out["rules"].to<JsonArray>(),alarms=out["alarms"].to<JsonArray>();
  for(uint8_t i=0;i<cfg.ruleCount;i++){
    auto& r=cfg.rules[i];auto item=rules.add<JsonObject>();item["days"]=r.days;item["minute"]=r.minute;item["enabled"]=r.enabled;
    item["theme"]=Settings::themes[r.theme];item["brightness"]=r.brightness;
  }
  for(uint8_t i=0;i<cfg.alarmCount;i++){
    auto& a=cfg.alarms[i];auto item=alarms.add<JsonObject>();item["days"]=a.days;item["minute"]=a.minute;item["enabled"]=a.enabled;item["label"]=a.label;
  }
}
namespace {
Config state;
int32_t lastRuleStamp=-1,lastEvaluatedMinute=-1;uint8_t lastRuleIndex=255;int32_t firedAlarms[maxAlarms]={-1,-1,-1};
}
const Config& config(){return state;}
void assign(const Config& cfg){
  state=cfg;
  lastRuleStamp=-1;lastRuleIndex=255;lastEvaluatedMinute=-1;
  for(auto &x:firedAlarms)x=-1;
}
Applied tick(const struct tm& t,bool synced){
  Applied out;
  if(!synced||t.tm_wday<0||t.tm_wday>6||t.tm_hour<0||t.tm_hour>23||t.tm_min<0||t.tm_min>59)return out;
  const uint8_t dayMask=1u<<((t.tm_wday+6)%7);
  const uint16_t minute=t.tm_hour*60+t.tm_min;
  const int32_t year=t.tm_year+1900;
  if(year<1970||year>2099||t.tm_yday<0||t.tm_yday>365)return out;
  const int32_t date=year*365+(year-1)/4-(year-1)/100+(year-1)/400+t.tm_yday;
  const int32_t minuteStamp=date*1440+minute;
  if(minuteStamp==lastEvaluatedMinute)return out;
  lastEvaluatedMinute=minuteStamp;
  // Find the latest already-due rule over the preceding week. This restores
  // day/night state after boot and catches skipped minutes without replaying
  // old alarms. A manually selected appearance remains until a newer rule.
  int32_t best=-1;uint8_t bestIndex=255;
  for(uint8_t i=0;i<state.ruleCount;i++){
    const auto& r=state.rules[i];if(!r.enabled)continue;
    for(int back=0;back<8;back++){
      const int weekday=(int(t.tm_wday)+6-back+14)%7;
      if(!(r.days&(1<<weekday))||(back==0&&r.minute>minute))continue;
      int32_t stamp=(date-back)*1440+r.minute;
      if(stamp>=best){best=stamp;bestIndex=i;}break;
    }
  }
  if(bestIndex!=255&&(best>lastRuleStamp||(best==lastRuleStamp&&bestIndex!=lastRuleIndex))){
    lastRuleStamp=best;lastRuleIndex=bestIndex;
    const auto& r=state.rules[bestIndex];out.changed=true;out.theme=r.theme;out.brightness=r.brightness;
  }
  for(uint8_t i=0;i<state.alarmCount;i++){
    const auto& a=state.alarms[i];
    if(a.enabled&&(a.days&dayMask)&&a.minute==minute&&firedAlarms[i]!=date){
      firedAlarms[i]=date;out.alertLabel=a.label;
    }
  }
  return out;
}
}
