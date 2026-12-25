#include "app/Settings.h"
#include <iostream>
#include <cassert>
int total=0;
void check(bool value,const char* name){++total;if(!value){std::cerr<<"FAIL "<<name<<"\n";std::exit(1);}std::cout<<"PASS "<<name<<"\n";}
bool apply(Settings& s,const char* text){
 JsonDocument d;assert(!deserializeJson(d,text));String error;Settings next=s;if(!next.apply(d.as<JsonObjectConst>(),error))return false;s=next;return true;
}
int main(){
 Settings s;
 check(s.theme=="weather","weather is default");
 check(s.themeMask==32767,"15 themes included in initial rotation");
 check(Settings::themeIndex("dynamic")==9&&Settings::themeIndex("minimal")==8&&Settings::themeIndex("orbit")==7,"new themes preserve original indices");
 check(Settings::validDate("2024-02-29"),"leap day");
 check(!Settings::validDate("2023-02-29"),"reject nonleap day");
 check(!Settings::validDate("2026-04-31"),"reject April 31");
 check(!Settings::validDate("2026-00-01"),"reject zero month");
 check(!Settings::validDate("2026-11-00"),"reject zero date");
 check(!Settings::validDate("20x6-12-01"),"reject malformed date");
 check(apply(s,R"({"brightness":0,"timezone":-720,"photoSeconds":1,"theme":"clock1"})"),"valid minimum numeric");
 check(s.brightness==0&&s.timezone==-720&&s.photoSeconds==1,"minimum stored");
 check(apply(s,R"({"brightness":100,"timezone":840,"photoSeconds":3600,"theme":"simple"})"),"valid maximum numeric");
 check(!apply(s,R"({"brightness":101})"),"reject brightness 101");
 check(!apply(s,R"({"timezone":841})"),"reject > UTC+14");
 check(!apply(s,R"({"hour24":"true"})"),"reject string bool");
 check(!apply(s,R"({"brightness":20.5})"),"reject fractional brightness");
 check(!apply(s,R"({"theme":"unsupported"})"),"reject unsupported theme");
 check(apply(s,R"({"accent":"#1Fb355","hourColor":"#123456","minuteColor":"#ABCD99","secondColor":"#ffffff","dateFormat":"ISO","clockFont":"digital"})"),"color/date/font settings");
 check(!apply(s,R"({"accent":"#nothex"})"),"reject nonhex color");
 // API applies on a copy, so restore validated fixture after failed update.
 s.accent="#123456";
 check(apply(s,R"({"themeAutoSwitch":true,"themeInterval":5,"themeSequence":["weather","clock3","album"]})"),"theme subset");
 check(s.themeMask==((1<<0)|(1<<1)|(1<<4)),"theme subset bitmask");
 check(!apply(s,R"({"themeSequence":[]})"),"reject empty subset");
 check(!apply(s,R"({"themeSequence":["alien"]})"),"reject invalid subset member");
 check(apply(s,R"({"city":"Москва","country":"ru","cityId":524901,"weatherKey":"abcd1234","timezoneAuto":true})"),"weather config");
 check(s.country=="RU"&&s.timezoneAuto,"country and automatic timezone");
 check(apply(s,R"({"weatherKey":"","cityId":0,"city":"Москва","country":"RU"})"),"switch to key-free weather: clear provider credentials");
 check(s.weatherKey.isEmpty()&&s.cityId==0&&s.city=="Москва"&&s.country=="RU","key-free weather preserves Cyrillic location");
 {JsonDocument weatherJson;s.json(weatherJson.to<JsonObject>());check(!weatherJson["weatherKeySet"].as<bool>()&&!weatherJson["weatherKey"].is<const char*>(),"cleared weather key not exposed");}
 s.weatherKey="abcd1234";
 check(!apply(s,R"({"weatherMedia":"../bad.gif"})"),"reject path escape");
 check(apply(s,R"({"weatherMedia":"snow.gif"})"),"valid weather gif name");
 check(apply(s,R"({"nightEnabled":true,"nightStart":1320,"nightEnd":420,"nightBrightness":8,"brightness":74})"),"cross midnight schedule");
 struct tm t{};t.tm_hour=23;check(s.effectiveBrightness(t,true)==8,"night before midnight");t.tm_hour=3;check(s.effectiveBrightness(t,true)==8,"night after midnight");t.tm_hour=7;check(s.effectiveBrightness(t,true)==74,"night end exclusive");t.tm_hour=12;check(s.effectiveBrightness(t,true)==74,"day brightness");t.tm_hour=2;check(s.effectiveBrightness(t,false)==74,"unsynced avoids wrong dim");
 check(apply(s,R"({"nightStart":480,"nightEnd":600})"),"same day schedule");t.tm_hour=8;check(s.effectiveBrightness(t,true)==8,"same day boundary");t.tm_hour=10;check(s.effectiveBrightness(t,true)==74,"same day end");
 JsonDocument out;s.json(out.to<JsonObject>());
 check(out["weatherKeySet"].as<bool>(),"key presence");
 check(!out["weatherKey"].is<const char*>(),"API never returns weather key");
 check(apply(s,R"({"city":"Москва","country":"RU","cityId":0,"weatherKey":""})"),"switch stored OpenWeather key to keyless provider");
 check(s.weatherKey.length()==0&&s.cityId==0&&s.city=="Москва"&&s.country=="RU","keyless provider preserves Cyrillic city and country");
 JsonDocument noKey;s.json(noKey.to<JsonObject>());
 check(!noKey["weatherKeySet"].as<bool>()&&!noKey["weatherKey"].is<const char*>(),"cleared weather secret remains absent in API");
 check(apply(s,R"({"city":"Симферополь","country":"","cityId":0,"weatherKey":""})")&&s.city=="Симферополь"&&s.country.length()==0,"keyless Cyrillic city without optional country accepted");
 check(out["themeSequence"].as<JsonArrayConst>().size()==3,"serialize selected themes");
 check(apply(s,R"({"theme":"dynamic","themeSequence":["orbit","dynamic"]})"),"new themes selectable");
 check(s.themeMask==((1<<7)|(1<<9)),"high theme bits preserved");
 check(Settings::themeIndex("timer")==10&&apply(s,R"({"theme":"timer","timerMin":180})"),"timer face and max duration");
 check(!apply(s,R"({"timerMin":181})"),"reject timer outside max");
 check(apply(s,R"({"themeSequence":["dynamic","weather","orbit"],"animationEnabled":false,"animationSpeed":3,"showSeconds":false,"showDate":false,"showForecast":false,"clockTitle":"Тест","weatherInterval":60,"screenSleep":true})"),"extended customization");
 check(s.themeOrder[0]==9&&s.themeOrder[1]==0&&s.themeOrder[2]==7,"sequence order is honored");
 check(!apply(s,R"({"themeSequence":["clock1","clock1"]})"),"duplicate theme rejected");
 check(!apply(s,R"({"animationSpeed":0})"),"animation below range rejected");
 check(!apply(s,R"({"clockTitle":"bad\u0000text"})"),"reject embedded NUL");
 check(!apply(s,R"({"clockTitle":"bad\ntext"})"),"reject controls");
 check(!apply(s,R"({"weatherInterval":19})"),"weather provider rate limit");
 check(s.effectiveBrightness(t,true)==0,"screen sleep overrides night/day");
 check(apply(s,R"({"screenSleep":false})"),"wake can be configured");
 std::cout<<total<<" PASS\n";
}
