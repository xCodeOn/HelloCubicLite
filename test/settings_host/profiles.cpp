#include "app/AppearanceProfiles.h"
#include "app/SettingsBackup.h"
#include <iostream>
#include <cassert>
int total=0;
void check(bool v,const char* n){if(!v){std::cerr<<"FAIL "<<n<<"\n";std::exit(1);}++total;std::cout<<"PASS "<<n<<"\n";}
bool apply(Settings& s,const char* txt){JsonDocument d;assert(!deserializeJson(d,txt));String err;Settings copy=s;if(!copy.apply(d.as<JsonObjectConst>(),err))return false;s=copy;return true;}
int main(){
 Settings old;
 check(old.palette=="graphite"&&old.clockScale==100&&old.cardStyle=="rounded"&&old.weatherLook=="outline"&&old.showHumidity&&old.showWeatherIcon,"RC3-compatible display defaults");
 check(apply(old,R"({"brightness":65,"theme":"clock1","city":"Москва","weatherKey":"private","timezone":180,"weatherMedia":"snow.gif"})"),"legacy fields accepted");
 check(apply(old,R"({"palette":"navy","clockScale":110,"cardStyle":"outline","weatherLook":"filled","showHumidity":false,"showWeatherIcon":false,"clockFont":"bold"})"),"extended appearance valid");
 check(!apply(old,R"({"palette":"pink"})"),"unknown palette rejected");
 check(!apply(old,R"({"clockScale":84})")&&!apply(old,R"({"clockScale":111})")&&!apply(old,R"({"clockScale":85.5})"),"clock scale boundaries enforced");
 check(apply(old,R"({"clockScale":85,"clockFont":"thin"})"),"min scale / thin font");
 check(!apply(old,R"({"cardStyle":"invisible"})")&&!apply(old,R"({"weatherLook":"none"})"),"styles strict");
 check(!apply(old,R"({"showHumidity":"false"})")&&!apply(old,R"({"showWeatherIcon":1})"),"flags strict");
 JsonDocument round;old.json(round.to<JsonObject>());
 Settings restored;String error;
 check(restored.apply(round.as<JsonObjectConst>(),error)&&restored.palette==old.palette&&restored.clockScale==old.clockScale&&restored.cardStyle==old.cardStyle&&restored.weatherLook==old.weatherLook&&!restored.showHumidity&&!restored.showWeatherIcon&&restored.clockFont=="thin","appearance serialization roundtrip");
 check(AppearanceProfiles::validSlot(1)&&AppearanceProfiles::validSlot(4)&&!AppearanceProfiles::validSlot(0)&&!AppearanceProfiles::validSlot(5),"slot bounds");
 JsonDocument p;p["schema"]=3;p["name"]="Работа";AppearanceProfiles::snapshot(old,p["look"].to<JsonObject>());
 check(AppearanceProfiles::validName(p["name"]),"Russian profile name");
 check(measureJson(p)<AppearanceProfiles::maxBytes,"bounded profile size");
 check(!p["look"]["weatherKey"].is<const char*>()&&!p["look"]["city"].is<const char*>()&&!p["look"]["timezone"].is<int>()&&!p["look"]["weatherMedia"].is<const char*>(),"no credentials, location or media included");
 Settings target;target.city="Berlin";target.weatherKey="different";target.timezone=60;target.weatherMedia="rain.gif";target.screenSleep=true;
 String name;
 check(AppearanceProfiles::decode(p.as<JsonObjectConst>(),target,name,error)&&name=="Работа"&&target.theme=="clock1"&&target.palette=="navy"&&target.clockScale==85&&target.brightness==65,"profile applied to current settings");
 check(target.city=="Berlin"&&target.weatherKey=="different"&&target.timezone==60&&target.weatherMedia=="rain.gif"&&target.screenSleep,"profile did not modify unrelated settings");
 p["look"]["weatherKey"]="malicious";check(!AppearanceProfiles::decode(p.as<JsonObjectConst>(),target,name,error)&&target.weatherKey=="different","unknown field injection rejected");
 p["look"].remove("weatherKey");p["look"].remove("theme");check(!AppearanceProfiles::decode(p.as<JsonObjectConst>(),target,name,error),"incomplete profile rejected");
 p["look"]["theme"]="clock1";p["look"]["clockScale"]=111;check(!AppearanceProfiles::decode(p.as<JsonObjectConst>(),target,name,error)&&target.clockScale==85,"invalid profile does not mutate candidate");
 p["look"]["clockScale"]=85;p["schema"]=4;check(!AppearanceProfiles::decode(p.as<JsonObjectConst>(),target,name,error),"unknown profile schema rejected");
 p["schema"]=3;
 for(const char* txt:{""," space","space ","abcdefghijklmnopqrstuvwxyz1234567","bad\nname"}){p["name"]=txt;check(!AppearanceProfiles::validName(p["name"]),"invalid profile name");}
 p["name"]="abcdefghijklmnopqrstuvwxyz123456";check(AppearanceProfiles::validName(p["name"]),"32-byte profile name");
 using A=AppearanceProfiles::Action;
 uint8_t slot=0;
 auto request=[&](const char* json){JsonDocument d;assert(!deserializeJson(d,json));return AppearanceProfiles::parseRequest(d.as<JsonObjectConst>(),slot);};
 check(request(R"({"action":"save","slot":2,"name":"Профиль"})")==A::save&&slot==2,"POST save command");
 check(request(R"({"action":"apply","slot":4})")==A::apply&&slot==4,"POST apply command");
 check(request(R"({"action":"delete","slot":1})")==A::remove&&slot==1,"POST delete command");
 check(request(R"({"action":"save\u0000","slot":2,"name":"abc"})")==A::invalid,"embedded NUL command denied");
 check(request(R"({"action":"apply","slot":"2"})")==A::invalid&&request(R"({"action":"apply","slot":2.5})")==A::invalid,"invalid slot type denied");
 check(request(R"({"action":"apply","slot":2,"weatherKey":"inject"})")==A::invalid,"extra fields denied");
 check(request(R"({"action":"save","slot":1})")==A::invalid&&request(R"({"action":"save","slot":1,"name":""})")==A::invalid,"missing/empty save name denied");
 check(request(R"({"action":"unknown","slot":1})")==A::invalid,"unknown action denied");
 // Legacy v1 profiles do not contain the new schema2 layout/world fields.
 JsonDocument legacy;legacy["schema"]=1;legacy["name"]="Old";AppearanceProfiles::snapshot(old,legacy["look"].to<JsonObject>());
 for(auto key:{"worldOffset","worldLabel","layoutSlots","layoutTitle","photoTransition","layoutRects"})legacy["look"].remove(key);
 target.worldOffset=330;check(AppearanceProfiles::decode(legacy.as<JsonObjectConst>(),target,name,error)&&target.worldOffset==330,"RC3/1.0.x legacy profile retains new field defaults");
 check(apply(old,R"({"theme":"widgets","worldOffset":840,"worldLabel":"Токио","layoutSlots":["clock","humidity","empty","world"],"layoutTitle":"Работа","photoTransition":"wipe"})"),"new 1.1.0 settings and theme");
 check(apply(old,R"({"layoutSlots":["clock","weather","empty","empty"],"layoutRects":[[0,0,4,2],[0,2,4,2],[0,0,2,2],[0,0,2,2]]})")&&old.layout.rect(0).w==4,"custom layout geometry accepted");
 JsonDocument current;AppearanceProfiles::snapshot(old,current["look"].to<JsonObject>());current["name"]="Custom";current["schema"]=3;
 check(AppearanceProfiles::decode(current.as<JsonObjectConst>(),target,name,error)&&target.layout.rect(0).w==4,"schema3 profile preserves geometry");
 current["schema"]=2;current["look"].remove("layoutRects");check(AppearanceProfiles::decode(current.as<JsonObjectConst>(),target,name,error)&&target.layout.rect(0).w==2,"schema2 profile migrates to fixed legacy geometry");
 check(apply(old,R"({"layoutSlots":["clock","humidity","empty","world"]})")&&old.layout.rect(0).w==2,"legacy slots reset default geometry");
 check(old.theme=="widgets"&&old.worldOffset==840&&old.layout.slots[2]==WidgetKind::Empty,"new settings committed");
 check(!apply(old,R"({"layoutSlots":["clock","empty","empty","invalid"]})")&&!apply(old,R"({"worldOffset":841})")&&!apply(old,R"({"photoTransition":"fade"})"),"new fields reject unsupported options");
 JsonDocument backup;SettingsBackup::snapshot(old,backup.to<JsonObject>());
 check(!backup["settings"].containsKey("weatherKey")&&!backup["settings"].containsKey("weatherKeySet")&&!backup["settings"].containsKey("weatherMedia"),"backup excludes secret/media binding");
 target.weatherKey="preserve";target.weatherMedia="rain.gif";
 check(SettingsBackup::restore(backup.as<JsonObjectConst>(),target,error)&&target.theme=="widgets"&&target.layout.slots[2]==WidgetKind::Empty&&target.weatherKey=="preserve"&&target.weatherMedia=="rain.gif","backup restores appearance and settings without credentials/media modifications");
 backup["settings"]["weatherKey"]="inject";
 check(!SettingsBackup::restore(backup.as<JsonObjectConst>(),target,error)&&target.weatherKey=="preserve","backup secret injection rejected");
 backup["settings"].remove("weatherKey");backup["settings"]["brightness"]=101;
 check(!SettingsBackup::restore(backup.as<JsonObjectConst>(),target,error)&&target.brightness==old.brightness,"invalid backup no mutate");
 backup["settings"]["brightness"]=50;backup["schema"]=0;
 check(!SettingsBackup::restore(backup.as<JsonObjectConst>(),target,error),"unknown backup schema rejected");
 std::cout<<total<<" PASS\n";
}
