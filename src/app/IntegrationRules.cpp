// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/IntegrationRules.h"
#include "app/LocalAccessPolicy.h"
#include "app/Settings.h"
#include <cstring>
namespace IntegrationRules {
namespace {
bool text(JsonVariantConst j,char* dst,size_t capacity,bool allowEmpty=false){
  if(!j.is<const char*>())return false;
  auto value=j.as<JsonString>();
  if((!allowEmpty&&!value.size())||value.size()>=capacity||!Settings::validText(value.c_str(),value.size()))return false;
  memcpy(dst,value.c_str(),value.size());dst[value.size()]=0;return true;
}
bool allowedKeys(JsonObjectConst o,const char* const* keys,size_t count){
  for(auto item:o){const auto key=item.key();bool valid=false;for(size_t i=0;i<count;i++){const size_t n=strlen(keys[i]);if(key.size()==n&&!memcmp(key.c_str(),keys[i],n)){valid=true;break;}}if(!valid)return false;}
  return true;
}
bool eq(JsonVariantConst j,const char* expected){auto t=j.as<JsonString>();size_t n=strlen(expected);return j.is<const char*>()&&t.size()==n&&!memcmp(t.c_str(),expected,n);}
bool bounded(JsonVariantConst j,uint32_t lo,uint32_t hi,uint32_t& n){if(!j.is<uint32_t>())return false;n=j.as<uint32_t>();return n>=lo&&n<=hi;}
bool topicValid(const char* topic){if(!*topic)return false;for(;*topic;++topic){const char c=*topic;if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='/'))return false;}return true;}
}
bool localIPv4(const char* host,uint32_t& result){
  if(!host||!*host)return false;result=0;
  for(unsigned i=0;i<4;i++){if(*host<'0'||*host>'9')return false;if(*host=='0'&&host[1]>='0'&&host[1]<='9')return false;unsigned v=0,digits=0;while(*host>='0'&&*host<='9'){if(++digits>3)return false;v=v*10+unsigned(*host++-'0');}if(v>255)return false;result=(result<<8)|v;if(i<3){if(*host++!='.')return false;}else if(*host)return false;}
  return LocalAccess::privateAddress(result);
}
bool broker(JsonObjectConst req,const Broker& old,Broker& next,String& password,bool& passwordUpdate){
  static const char* const keys[]={"action","enabled","host","port","topic","username","password"};
  passwordUpdate=false; next=old;
  if(!allowedKeys(req,keys,7)||!eq(req["action"],"mqtt")||!req["enabled"].is<bool>())return false;
  next.enabled=req["enabled"].as<bool>();
  if(req.containsKey("host")&&!text(req["host"],next.host,sizeof next.host,!next.enabled))return false;
  uint32_t ip;if((next.enabled||next.host[0])&&!localIPv4(next.host,ip))return false;
  if(req.containsKey("port")){uint32_t n;if(!bounded(req["port"],1,65535,n))return false;next.port=n;}
  if(req.containsKey("topic")&&!text(req["topic"],next.topic,sizeof next.topic))return false;
  if(!topicValid(next.topic))return false;
  if(req.containsKey("username")&&!text(req["username"],next.username,sizeof next.username,true))return false;
  if(req.containsKey("password")){char value[65];if(!text(req["password"],value,sizeof value,true))return false;password=value;passwordUpdate=true;}
  return true;
}
bool command(JsonObjectConst req,State& state,uint32_t now){
  const auto a=req["action"];State next=state;uint32_t n=0;
  if(eq(a,"notify")){
    static const char* const keys[]={"action","text","ttl","token"};
    if(!allowedKeys(req,keys,4)||!text(req["text"],next.view.notification,sizeof next.view.notification)||!bounded(req["ttl"],1,900,n))return false;
    next.notificationUntil=now+n*1000u;
  }else if(eq(a,"clear")){
    static const char* const keys[]={"action","token"};if(!allowedKeys(req,keys,2))return false;
    next.view.notification[0]=0;next.notificationUntil=0;
  }else if(eq(a,"metric")){
    static const char* const keys[]={"action","label","value","ttl","token"};
    if(!allowedKeys(req,keys,5)||!text(req["label"],next.view.metricLabel,sizeof next.view.metricLabel,true)||!text(req["value"],next.view.metricValue,sizeof next.view.metricValue,true)||!bounded(req["ttl"],1,86400,n))return false;
    if((!*next.view.metricLabel)!=(!*next.view.metricValue))return false;
    next.metricUntil=next.view.metricLabel[0]?now+n*1000u:0;
  }else if(eq(a,"event")){
    static const char* const keys[]={"action","title","at","token"};
    if(!allowedKeys(req,keys,4)||!bounded(req["at"],0,2147483647u,n)||(n&&n<1600000000u)||!text(req["title"],next.view.eventTitle,sizeof next.view.eventTitle,n==0))return false;
    if(!n)next.view.eventTitle[0]=0;next.view.eventAt=n;
  }else return false;
  next.view.generation=state.view.generation+1;state=next;return true;
}
uint32_t remaining(uint32_t expiry,uint32_t now){int32_t delta=(int32_t)(expiry-now);return delta>0?(uint32_t(delta)+999u)/1000u:0;}
void expire(State& state,uint32_t now){bool changed=false;
  if(*state.view.notification&&!remaining(state.notificationUntil,now)){state.view.notification[0]=0;changed=true;}
  if(*state.view.metricLabel&&!remaining(state.metricUntil,now)){state.view.metricLabel[0]=0;state.view.metricValue[0]=0;changed=true;}
  if(changed)++state.view.generation;
}
void stateJson(const State& state,JsonObject out,uint32_t now){
  auto n=out["notification"].to<JsonObject>();n["text"]=state.view.notification;n["remaining"]=*state.view.notification?remaining(state.notificationUntil,now):0u;
  auto m=out["metric"].to<JsonObject>();m["label"]=state.view.metricLabel;m["value"]=state.view.metricValue;m["remaining"]=*state.view.metricLabel?remaining(state.metricUntil,now):0u;
  auto e=out["event"].to<JsonObject>();e["title"]=state.view.eventTitle;e["at"]=state.view.eventAt;out["generation"]=state.view.generation;
}
}
